#include "Renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <format>
#include <iterator>
#include <memory>
#include <mutex>
#include <print>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Color.hpp"
#include "Graphics.hpp"
#include "ImGui/ImGuiManager.hpp"
#include "Rect.hpp"
#include "RenderingTypes.hpp"
#include "SexyAppBase.hpp"
#include "Shader.hpp"
#include "TriVertex.hpp"
#include "Window.hpp"

using namespace Sexy;

static constexpr GLuint VERTEX_TEXTURE_MASK = 31; // which texture it is
static constexpr GLuint VERTEX_UNTEXTURED = 31;
static constexpr GLuint VERTEX_ADDITIVE = 32;

const char *const Renderer::DEFAULT_VERTEX_SHADER = R"glsl(
#version 330 core

layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aTex;
layout(location = 2) in vec4 aColor;
layout(location = 3) in uint aTexture;

uniform mat4 uProjection;

out vec2 vTexCoord;
out vec4 vColor;
flat out uint vTexture;

void main() {
    gl_Position = uProjection * vec4(aPos, 0.0, 1.0);
    vTexCoord = aTex;
    vColor = aColor;
    vTexture = aTexture;
}
)glsl";

// What it returns is multiplied by its alpha, so that normal and additive colors are blended in the same way.
namespace {

std::string GetDefaultFragmentShader() {
  std::string aCases;
  for (size_t i = 0; i < GLDrawBatch::MAX_TEXTURES; i++) {
    aCases += std::format("\tcase {0}u: return textureLod(uTextures[{0}], vTexCoord, 0.0);\n", i);
  }

  return std::format(R"glsl(
#version 330 core

in vec2 vTexCoord;
in vec4 vColor;
flat in uint vTexture;

uniform sampler2D uTextures[{}];

out vec4 FragColor;

vec4 GetTexel() {{
	switch (vTexture & {}u)
	{{
{}	default: return vec4(1.0);
	}}
}}

void main() {{
	vec4 aColor = clamp(GetTexel() * vColor, 0.0, 1.0);
	FragColor = vec4(aColor.rgb * aColor.a, (vTexture & {}u) != 0u ? 0.0 : aColor.a);
}}
)glsl",
                     GLDrawBatch::MAX_TEXTURES, VERTEX_TEXTURE_MASK, aCases, VERTEX_ADDITIVE);
}

// Multiplies two color components given as 0 to 255.
constexpr uint32_t MultiplyComponent(uint32_t theA, uint32_t theB) {
  return (theA * theB + 127u) / 255u;
}

// OpenGL interprets the pointer argument as a byte offset into the bound vertex buffer.
const void *VertexOffset(size_t theOffset) {
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast, performance-no-int-to-ptr)
  return theOffset == 0 ? nullptr : reinterpret_cast<const void *>(theOffset);
}

void *LoadOpenGLSymbol(const char *theName) {
  const SDL_FunctionPointer aFunction = SDL_GL_GetProcAddress(theName);
  if (aFunction == nullptr) {
    return nullptr;
  }
  // GLAD 1 uses void * for procedure addresses. Both supported ABIs share their pointer representation.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  return reinterpret_cast<void *>(aFunction);
}

} // namespace

bool Renderer::gRenderingPreDrawError = false;
int Renderer::gGLTextureCount = 0;
uint64_t Renderer::gGLUsedMemoryCount = 0;

Renderer::Renderer(SexyAppBase *theApp)
    : mApp(theApp), mWidth(theApp->GetScreenWidth()), mHeight(theApp->mHeight), mPresentationRect(0, 0, mWidth, mHeight),
      mDestRect(0, 0, mWidth, mHeight) {
}

Renderer::~Renderer() {
  if (mContext != nullptr) {
    Cleanup();
  }
}

bool Renderer::Init() {
  if (mSceneBegun) {
    Cleanup();
  }

  bool const aResult = InitGLContext() && InitBuffers();
  if (!aResult) {
    return false;
  }

  SDL_DisplayID aDisplayID = SDL_GetDisplayForWindow(mApp->mWindow->mInternalWindow);
  if (aDisplayID == 0u) {
    aDisplayID = SDL_GetPrimaryDisplay();
  }
  const SDL_DisplayMode *aMode = (aDisplayID != 0u) ? SDL_GetCurrentDisplayMode(aDisplayID) : nullptr;
  mRefreshRate = (aMode && aMode->refresh_rate > 0) ? static_cast<int>(aMode->refresh_rate) : 60;
  if (mRefreshRate == 0) {
    mRefreshRate = 60;
  }
  mMillisecondsPerFrame = 1000 / mRefreshRate;

  if (!mTriedToSetVSync && !SDL_GL_SetSwapInterval(mApp->mWaitForVSync ? 1 : 0)) {
    SDL_GL_SetSwapInterval(1);
  }
  int aVSync = 0;
  SDL_GL_GetSwapInterval(&aVSync);
  mApp->mWaitForVSync = aVSync != 0;
  mApp->mVSyncBroken = aVSync == 0;
  mCurrentShader = nullptr;

  mSceneBegun = true;
  mTriedToSetVSync = true;
  return true;
}

RendererError Renderer::UpdateVSync() const {
  if (!SDL_GL_SetSwapInterval(mApp->mWaitForVSync ? 1 : 0)) {
    return RendererError::ERROR_VSYNC;
  }
  return RendererError::ERROR_NONE;
}

std::vector<uint32_t> Renderer::CaptureFrameBuffer() const {
  if (mWidth <= 0 || mHeight <= 0) {
    return {};
  }

  glBindFramebuffer(GL_READ_FRAMEBUFFER, mFBO);
  std::vector<uint32_t> aPixels(static_cast<size_t>(mWidth) * static_cast<size_t>(mHeight));
  glReadPixels(0, 0, mWidth, mHeight, GL_BGRA, GL_UNSIGNED_BYTE, aPixels.data());
  for (int y = 0; y < mHeight / 2; ++y) {
    uint32_t *row = aPixels.data() + y * mWidth;
    uint32_t *opp = aPixels.data() + (mHeight - 1 - y) * mWidth;
    std::swap_ranges(row, row + mWidth, opp);
  }
  return aPixels;
}

void Renderer::Cleanup() {
  mSceneBegun = false;

  mDefaultShader.reset();
  for (const std::unique_ptr<Shader> &aShader : mCustomShaders) {
    aShader->Unload();
  }
  mCurrentShader = nullptr;

  if (mContext != nullptr) {
    for (Image *anImage : mImageSet) {
      if (anImage->mFBO != 0) {
        anImage->GetBits();
      }
      anImage->mGPUData.reset();
      anImage->DeleteRenderTarget();
    }
    mImageSet.clear();

    mDrawBatches.clear();
    mBatchVertices.Clear();

    if (mFBOTexture != 0) {
      glDeleteTextures(1, &mFBOTexture);
      mFBOTexture = 0;
    }
    if (mVBO != 0) {
      glDeleteBuffers(1, &mVBO);
      mVBO = 0;
      mVBOCapacity = 0;
    }
    if (mVAO != 0) {
      glDeleteVertexArrays(1, &mVAO);
      mVAO = 0;
    }
    if (mFBO != 0) {
      glDeleteFramebuffers(1, &mFBO);
      mFBO = 0;
    }

    const std::array<GLuint, 2> aSamplers = {mSamplerWrap, mSamplerClamp};
    glDeleteSamplers(static_cast<GLsizei>(aSamplers.size()), aSamplers.data());
    mSamplerWrap = 0;
    mSamplerClamp = 0;

    SDL_GL_DestroyContext(mContext);
    mContext = nullptr;
  }
  mScreenImage.reset();
  gGLTextureCount = 0;
  gGLUsedMemoryCount = 0;
}

void Renderer::CreateScreenImage() {
  mScreenImage = std::make_unique<Image>(mApp);
  mScreenImage->Create(mWidth, mHeight);
}

bool Renderer::InitGLContext() {
  // 3.3 is the minimum: shaders use #version 330 core and glGenSamplers/glBindSampler require GL 3.3
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  mContext = SDL_GL_CreateContext(mApp->mWindow->mInternalWindow);
  if (!mContext) {
    return false;
  }

  SDL_GL_MakeCurrent(mApp->mWindow->mInternalWindow, mContext);

  if (gladLoadGLLoader(LoadOpenGLSymbol) == 0) {
    return false;
  }

  std::string aVersionString = "Unknown";
  if (const GLubyte *aGLVersion = glGetString(GL_VERSION)) {
    const auto *anEnd = std::ranges::find(aGLVersion, std::unreachable_sentinel, GLubyte{});
    aVersionString.assign(aGLVersion, anEnd);
  }
  std::print("[SexyAppFramework] - OpenGL Version: {}\n", aVersionString);

  mDefaultShader = std::make_unique<Shader>();
  if (!mDefaultShader->LoadFromSource(DEFAULT_VERTEX_SHADER, GetDefaultFragmentShader())) {
    std::print("[SexyAppFramework] - Failed to compile the OpenGL shaders\n");
    mDefaultShader.reset();
    return false;
  }
  mDefaultShader->Use();
  for (size_t i = 0; i < GLDrawBatch::MAX_TEXTURES; i++) {
    mDefaultShader->SetUniform(std::format("uTextures[{}]", i), static_cast<int>(i));
  }

  for (const std::unique_ptr<Shader> &aShader : mCustomShaders) {
    aShader->Reload();
  }

  CreateScreenImage();
  return true;
}

void Renderer::CreateFBO() {
  glGenFramebuffers(1, &mFBO);
  glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
  glGenTextures(1, &mFBOTexture);

  glBindTexture(GL_TEXTURE_2D, mFBOTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, mWidth, mHeight, 0, GL_BGRA, GL_UNSIGNED_BYTE, nullptr);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mFBOTexture, 0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::print("[SexyAppFramework] - OpenGL Framebuffer creation failed: {}\n", glCheckFramebufferStatus(GL_FRAMEBUFFER));
  }

  gGLTextureCount++;
  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

bool Renderer::InitBuffers() {
  glGenVertexArrays(1, &mVAO);
  glGenBuffers(1, &mVBO);

  glBindVertexArray(mVAO);
  glBindBuffer(GL_ARRAY_BUFFER, mVBO);

  mVBOCapacity = MAX_VERTICES;
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mVBOCapacity * sizeof(Vertex)), nullptr, GL_STREAM_DRAW);

  // position
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), VertexOffset(offsetof(Vertex, mPos)));

  // texcoord
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), VertexOffset(offsetof(Vertex, mTexCoord)));

  // color
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), VertexOffset(offsetof(Vertex, mColor)));

  // texture
  glEnableVertexAttribArray(3);
  glVertexAttribIPointer(3, 1, GL_UNSIGNED_INT, sizeof(Vertex), VertexOffset(offsetof(Vertex, mTexture)));

  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  mBatchVertices.Reserve(MAX_VERTICES);
  mDrawBatches.reserve(256);

  CreateFBO();

  auto const aInitSampler = [](GLuint &theOutSampler, GLint theWrap) {
    glGenSamplers(1, &theOutSampler);
    glSamplerParameteri(theOutSampler, GL_TEXTURE_WRAP_S, theWrap);
    glSamplerParameteri(theOutSampler, GL_TEXTURE_WRAP_T, theWrap);
    glSamplerParameteri(theOutSampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glSamplerParameteri(theOutSampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  };

  aInitSampler(mSamplerWrap, GL_REPEAT);
  aInitSampler(mSamplerClamp, GL_CLAMP_TO_EDGE);

  return true;
}

// Orphans or grows the vertex buffer and uploads the vertices of the whole frame in a single transfer.
void Renderer::UploadVertices() {
  const size_t aTotalVertices = mBatchVertices.Size();
  if (aTotalVertices > mVBOCapacity) {
    mVBOCapacity = std::max(aTotalVertices, mVBOCapacity * 2);
  }

  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mVBOCapacity * sizeof(Vertex)), nullptr, GL_STREAM_DRAW);
  glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(aTotalVertices * sizeof(Vertex)), mBatchVertices.Data());
}

void Renderer::ApplyBatchShader(DrawState &theState, const GLDrawBatch &theBatch) const {
  const Shader *aShader = theBatch.mState.mShader ? theBatch.mState.mShader : mDefaultShader.get();
  if (aShader != theState.mShader) {
    theState.mShader = aShader;
    aShader->Use();
    glUniformMatrix4fv(aShader->mLocProjection, 1, GL_FALSE, glm::value_ptr(theState.mProjection));
  }

  if (theBatch.mState.mShader != nullptr) {
    if (aShader->mLocUseTexture != -1) {
      glUniform1i(aShader->mLocUseTexture, theBatch.mNumTextures > 0 ? 1 : 0);
    }
    if (aShader->mLocBlendMode != -1) {
      glUniform1i(aShader->mLocBlendMode, static_cast<int>(theBatch.mState.mBlendMode) - 1);
    }
  }
}

void Renderer::ApplyBatchBlendMode(DrawState &theState, const GLDrawBatch &theBatch) {
  const BlendMode aBlendMode = theBatch.mState.mBlendMode;
  if (aBlendMode == theState.mBlendMode) {
    return;
  }

  theState.mBlendMode = aBlendMode;
  glEnable(GL_BLEND);
  switch (aBlendMode) {
  case BlendMode::BLENDMODE_PREMULTIPLIED:
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    break;
  case BlendMode::BLENDMODE_NORMAL:
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    break;
  case BlendMode::BLENDMODE_ADD:
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
    break;
  case BlendMode::BLENDMODE_MULTIPLY:
    glBlendFuncSeparate(GL_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    break;
  case BlendMode::BLENDMODE_NONE:
    glDisable(GL_BLEND);
    break;
  }
}

void Renderer::ApplyBatchTextures(DrawState &theState, const GLDrawBatch &theBatch) {
  for (size_t i = 0; i < theBatch.mNumTextures; i++) {
    const GLDrawBatch::Texture &aTexture = theBatch.mTextures[i];
    GLDrawBatch::Texture &aBound = theState.mTextures[i];
    if (aTexture.mID != aBound.mID) {
      glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + i));
      glBindTexture(GL_TEXTURE_2D, aTexture.mID);
    }
    if (aTexture.mSampler != aBound.mSampler) {
      glBindSampler(static_cast<GLuint>(i), aTexture.mSampler);
    }
    aBound = aTexture;
  }
}

void Renderer::ApplyBatchScissor(DrawState &theState, const GLDrawBatch &theBatch) const {
  if (!theBatch.mState.mHasClipRect) {
    if (theState.mScissorEnabled) {
      glDisable(GL_SCISSOR_TEST);
    }
    theState.mScissorEnabled = false;
    return;
  }

  if (!theState.mScissorEnabled) {
    glEnable(GL_SCISSOR_TEST);
    theState.mScissorEnabled = true;
  }
  if (theBatch.mState.mClipRect != theState.mScissorRect) {
    const Rect &aRect = theState.mScissorRect = theBatch.mState.mClipRect;
    glScissor(aRect.mX, theState.mFlipClipRect ? mDestRect.mHeight - aRect.mHeight - aRect.mY : aRect.mY, aRect.mWidth, aRect.mHeight);
  }
}

// Draws the batches into the current framebuffer, changing only the state that differs between them.
void Renderer::DrawBatches(const glm::mat4 &theProjection, bool theFlipClipRect) {
  DrawState aState;
  aState.mProjection = theProjection;
  aState.mFlipClipRect = theFlipClipRect;

  for (const GLDrawBatch &aBatch : mDrawBatches) {
    ApplyBatchShader(aState, aBatch);
    ApplyBatchBlendMode(aState, aBatch);
    ApplyBatchTextures(aState, aBatch);
    ApplyBatchScissor(aState, aBatch);

    glDrawArrays(aBatch.mState.mPrimitiveType, static_cast<GLint>(aBatch.mFirstVertex), static_cast<GLsizei>(aBatch.mVertexCount));
  }

  // Leave no texture bound, so a texture can't stay bound for sampling while it is a render target
  for (size_t i = 0; i < GLDrawBatch::MAX_TEXTURES; i++) {
    if (aState.mTextures[i].mID != 0) {
      glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + i));
      glBindTexture(GL_TEXTURE_2D, 0);
    }
    if (aState.mTextures[i].mSampler != 0) {
      glBindSampler(static_cast<GLuint>(i), 0);
    }
  }
  glActiveTexture(GL_TEXTURE0);
  if (aState.mScissorEnabled) {
    glDisable(GL_SCISSOR_TEST);
  }
  glDisable(GL_BLEND);
}

void Renderer::FlushToImage(Image &theImage) {
  if (mDrawBatches.empty()) {
    return;
  }

  theImage.MakeRenderTarget();

  glDisable(GL_SCISSOR_TEST);
  glBindFramebuffer(GL_FRAMEBUFFER, theImage.mFBO);
  glViewport(0, 0, theImage.mWidth, theImage.mHeight);
  glBindVertexArray(mVAO);
  glBindBuffer(GL_ARRAY_BUFFER, mVBO);
  UploadVertices();
  // The rows of an image's texture go from top to bottom
  DrawBatches(glm::ortho(0.0f, static_cast<float>(theImage.mWidth), 0.0f, static_cast<float>(theImage.mHeight), -1.0f, 1.0f), false);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  // The pixels in memory are no longer right
  theImage.mBits = std::vector<uint32_t>{};
}

void Renderer::Present() const {
  ImGuiManager::Flush();
  SDL_GL_SwapWindow(mApp->mWindow->mInternalWindow);
}

bool Renderer::Redraw(Rect * /*theClipRect*/) {
  if (mDrawBatches.empty()) {
    Present();
    return !gRenderingPreDrawError;
  }

  // Clear default framebuffer (letterbox bars)
  glDisable(GL_SCISSOR_TEST);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
  glViewport(0, 0, mWidth, mHeight);

  glBindVertexArray(mVAO);
  glBindBuffer(GL_ARRAY_BUFFER, mVBO);
  UploadVertices();
  DrawBatches(glm::ortho(0.0f, static_cast<float>(mWidth), static_cast<float>(mHeight), 0.0f, -1.0f, 1.0f), true);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  // Blit logical FBO to presentation rect on window framebuffer
  glBindFramebuffer(GL_READ_FRAMEBUFFER, mFBO);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
  glBlitFramebuffer(0, 0, mWidth, mHeight, mPresentationRect.mX, mPresentationRect.mY,
                    mPresentationRect.mX + mPresentationRect.mWidth,
                    mPresentationRect.mY + mPresentationRect.mHeight, GL_COLOR_BUFFER_BIT, GL_LINEAR);

  mDrawBatches.clear();
  mBatchVertices.Clear();
  Present();

  return !gRenderingPreDrawError;
}

Shader *Renderer::CreateShader(const std::string &theVertShader, const std::string &theFragShader) {
  auto aShader = std::make_unique<Shader>();
  if (!aShader->LoadFromSource(theVertShader, theFragShader)) {
    return nullptr;
  }

  return mCustomShaders.emplace_back(std::move(aShader)).get();
}

RenderingInfo Renderer::GetRenderingInfo() {
  RenderingInfo anInfo{};
  anInfo.mUsedVideoMemory = static_cast<int>(gGLUsedMemoryCount);
  anInfo.mNumTextures = gGLTextureCount;
  return anInfo;
}

void Renderer::UpdateViewport() {
  int aWindowWidth = 0;
  int aWindowHeight = 0;
  if (!SDL_GetWindowSize(mApp->mWindow->mInternalWindow, &aWindowWidth, &aWindowHeight)) {
    return;
  }
  if (aWindowWidth <= 0 || aWindowHeight <= 0 || mWidth <= 0 || mHeight <= 0) {
    return;
  }

  float const aWindowAspect = static_cast<float>(aWindowWidth) / static_cast<float>(aWindowHeight);
  float const aLogicalAspect = static_cast<float>(mWidth) / static_cast<float>(mHeight);

  Rect aViewport;
  if (aWindowAspect > aLogicalAspect) {
    const int aWidth = static_cast<int>(aLogicalAspect * aWindowHeight);
    aViewport = Rect((aWindowWidth - aWidth) / 2, 0, aWidth, aWindowHeight);
  } else {
    const int aHeight = static_cast<int>(aWindowWidth / aLogicalAspect);
    aViewport = Rect(0, (aWindowHeight - aHeight) / 2, aWindowWidth, aHeight);
  }

  mPresentationRect = aViewport;
}

bool Renderer::CreateImageTexture(Image *theImage) {
  if (theImage == nullptr) {
    return false;
  }

  if (theImage->mGPUData == nullptr) {
    theImage->mGPUData = std::make_unique<TextureData>();
    AddImage(theImage);
  }

  theImage->mGPUData->Update(theImage);
  return true;
}

TextureData::~TextureData() {
  Release();
}

void TextureData::Release() {
  Renderer::gGLUsedMemoryCount -= mTexMemSize;
  mTexMemSize = 0;
  mWidth = 0;
  mHeight = 0;

  if (!mIsRenderTarget && mTexID != 0) {
    glDeleteTextures(1, &mTexID);
    Renderer::gGLTextureCount--;
  }
  mTexID = 0;
  mIsRenderTarget = false;
}

void TextureData::Update(Image *theImage) {
  const bool aIsRenderTarget = theImage->mFBO != 0;
  if (mTexID != 0 && mIsRenderTarget == aIsRenderTarget && (!aIsRenderTarget || mTexID == theImage->mTexID) &&
      mWidth == theImage->mWidth && mHeight == theImage->mHeight && mBitsChangedCount == theImage->mBitsChangedCount) {
    return;
  }

  if (aIsRenderTarget) {
    Release();
    mTexID = theImage->mTexID;
    mIsRenderTarget = true;
    mWidth = theImage->mWidth;
    mHeight = theImage->mHeight;
    mBitsChangedCount = theImage->mBitsChangedCount;
    mTexMemSize = mWidth * mHeight * 4;
    Renderer::gGLUsedMemoryCount += mTexMemSize;
    return;
  }

  const uint32_t *aBits = theImage->GetBits();
  theImage->CommitBits();

  if (mTexID == 0 || mIsRenderTarget || mWidth != theImage->mWidth || mHeight != theImage->mHeight) {
    Release();

    glGenTextures(1, &mTexID);
    glBindTexture(GL_TEXTURE_2D, mTexID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    const bool aIsA4R4G4B4 = (theImage->mGPUFlags & IMAGE_FLAG_USE_A4R4G4B4) != 0;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, aIsA4R4G4B4 ? GL_RGBA4 : GL_RGBA8, theImage->mWidth, theImage->mHeight, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, aBits);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    mPixelFormat = aIsA4R4G4B4 ? PixelFormat::PIXEL_FORMAT_A4R4G4B4 : PixelFormat::PIXEL_FORMAT_A8R8G8B8;
    mWidth = theImage->mWidth;
    mHeight = theImage->mHeight;
    mTexMemSize = mWidth * mHeight * (aIsA4R4G4B4 ? 2 : 4);
    Renderer::gGLTextureCount++;
    Renderer::gGLUsedMemoryCount += mTexMemSize;
  } else if (aBits != nullptr) {
    glBindTexture(GL_TEXTURE_2D, mTexID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, mWidth, mHeight, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, aBits);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  }
  mBitsChangedCount = theImage->mBitsChangedCount;
  theImage->ReleaseBits();
}

void Renderer::AddImage(Image *theImage) {
  auto const aLock = std::scoped_lock(mCritSect);
  mImageSet.insert(theImage);
}

void Renderer::RemoveImage(Image *theImage) {
  theImage->mGPUData.reset();
  auto const aLock = std::scoped_lock(mCritSect);
  mImageSet.erase(theImage);
}

BlendMode Renderer::ChooseBlendMode(int theBlendMode) {
  switch (theBlendMode) {
  case Graphics::DRAWMODE_ADDITIVE:
    return BlendMode::BLENDMODE_ADD;
  case Graphics::DRAWMODE_MULTIPLY:
    return BlendMode::BLENDMODE_MULTIPLY;
  default:
    return BlendMode::BLENDMODE_NORMAL;
  }
}

// Batching & Rendering

int GLDrawBatch::FindTexture(const Texture &theTexture) {
  for (size_t i = 0; i < mNumTextures; i++) {
    if (mTextures[i].mID == theTexture.mID && mTextures[i].mSampler == theTexture.mSampler) {
      return static_cast<int>(i);
    }
  }

  const size_t aMaxTextures = mState.mShader ? 1 : MAX_TEXTURES;
  if (mNumTextures == aMaxTextures) {
    return -1;
  }
  mTextures[mNumTextures] = theTexture;
  return static_cast<int>(mNumTextures++);
}

// Kept simple, since it runs for everything that is drawn, also in unoptimized builds.
Vertex *Renderer::AddVertices(GLenum thePrimitiveType,
                              GLuint theTextureID,
                              int theDrawMode,
                              bool theHasClipRect,
                              const Rect &theClipRect,
                              uint32_t theVertexCount) {
  GLDrawBatch::State aState;
  aState.mPrimitiveType = thePrimitiveType;
  aState.mBlendMode = ChooseBlendMode(theDrawMode);
  aState.mShader = mCurrentShader;
  aState.mHasClipRect = theHasClipRect;
  aState.mClipRect = theClipRect;
  GLuint aVertexTexture = 0;
  if (mCurrentShader == nullptr && aState.mBlendMode != BlendMode::BLENDMODE_MULTIPLY) {
    if (aState.mBlendMode == BlendMode::BLENDMODE_ADD) {
      aVertexTexture |= VERTEX_ADDITIVE;
    }
    aState.mBlendMode = BlendMode::BLENDMODE_PREMULTIPLIED;
  }

  const GLDrawBatch::Texture aTexture = {
      theTextureID,
      mCurrentUVWrapMode == TextureUVWrapMode::UV_WRAP ? mSamplerWrap : mSamplerClamp,
  };
  GLDrawBatch *aBatch = mDrawBatches.empty() ? nullptr : &mDrawBatches.back();
  int aTextureIndex = -1;
  // Other shaders are told if there is a texture
  if (aBatch != nullptr && aBatch->HasState(aState) &&
      (mCurrentShader == nullptr || aBatch->mVertexCount == 0 || (aBatch->mNumTextures > 0) == (theTextureID != 0))) {
    aTextureIndex = theTextureID != 0 ? aBatch->FindTexture(aTexture) : static_cast<int>(VERTEX_UNTEXTURED);
  }
  if (aTextureIndex < 0) {
    aBatch = &mDrawBatches.emplace_back();
    aBatch->mState = aState;
    aBatch->mFirstVertex = static_cast<uint32_t>(mBatchVertices.Size());
    if (theTextureID != 0) {
      aBatch->mTextures[0] = aTexture;
      aBatch->mNumTextures = 1;
      aTextureIndex = 0;
    } else {
      aTextureIndex = static_cast<int>(VERTEX_UNTEXTURED);
    }
  }
  aBatch->mVertexCount += theVertexCount;
  aVertexTexture |= static_cast<GLuint>(aTextureIndex);

  Vertex *aVertices = mBatchVertices.Append(theVertexCount).data();
  for (uint32_t i = 0; i < theVertexCount; i++) {
    aVertices[i].mTexture = aVertexTexture;
  }
  return aVertices;
}

void Renderer::EmitQuad(GLuint theTextureID,
                        const glm::vec2 &p0,
                        const glm::vec2 &p1,
                        const glm::vec2 &p2,
                        const glm::vec2 &p3,
                        float u0,
                        float v0,
                        float u1,
                        float v1,
                        uint32_t theColor,
                        int theDrawMode,
                        bool theHasClipRect,
                        const Rect &theClipRect) {
  Vertex *v = AddVertices(GL_TRIANGLES, theTextureID, theDrawMode, theHasClipRect, theClipRect, 6);
  v[0].mPos = p0;
  v[0].mTexCoord = {u0, v0};
  v[1].mPos = p1;
  v[1].mTexCoord = {u1, v0};
  v[2].mPos = p2;
  v[2].mTexCoord = {u1, v1};
  v[3].mPos = p2;
  v[3].mTexCoord = {u1, v1};
  v[4].mPos = p3;
  v[4].mTexCoord = {u0, v1};
  v[5].mPos = p0;
  v[5].mTexCoord = {u0, v0};
  for (int i = 0; i < 6; i++) {
    v[i].mColor = theColor;
  }
}

void Renderer::Blt(Image *theImage,
                   float theX,
                   float theY,
                   const Rect &theSrcRect,
                   const Color &theColor,
                   int theDrawMode) {
  if (!CreateImageTexture(theImage)) {
    return;
  }

  const float aInvW = 1.0f / static_cast<float>(theImage->mWidth);
  const float aInvH = 1.0f / static_cast<float>(theImage->mHeight);
  const float u0 = static_cast<float>(theSrcRect.mX) * aInvW;
  const float v0 = static_cast<float>(theSrcRect.mY) * aInvH;
  const float u1 = static_cast<float>(theSrcRect.mX + theSrcRect.mWidth) * aInvW;
  const float v1 = static_cast<float>(theSrcRect.mY + theSrcRect.mHeight) * aInvH;

  const Rect aNoClip;
  EmitQuad(theImage->mGPUData->mTexID,
           {theX, theY},
           {theX + theSrcRect.mWidth, theY},
           {theX + theSrcRect.mWidth, theY + theSrcRect.mHeight},
           {theX, theY + theSrcRect.mHeight},
           u0, v0, u1, v1,
           PackColor(theColor), theDrawMode,
           false, aNoClip);
}

void Renderer::BltClipF(Image *theImage,
                        float theX,
                        float theY,
                        const Rect &theSrcRect,
                        const Rect &theClipRect,
                        const Color &theColor,
                        int theDrawMode) {
  if (!CreateImageTexture(theImage)) {
    return;
  }

  const bool aHasClip = (theClipRect != mDestRect);
  const float aInvW = 1.0f / static_cast<float>(theImage->mWidth);
  const float aInvH = 1.0f / static_cast<float>(theImage->mHeight);
  const float u0 = static_cast<float>(theSrcRect.mX) * aInvW;
  const float v0 = static_cast<float>(theSrcRect.mY) * aInvH;
  const float u1 = static_cast<float>(theSrcRect.mX + theSrcRect.mWidth) * aInvW;
  const float v1 = static_cast<float>(theSrcRect.mY + theSrcRect.mHeight) * aInvH;

  EmitQuad(theImage->mGPUData->mTexID,
           {theX, theY},
           {theX + theSrcRect.mWidth, theY},
           {theX + theSrcRect.mWidth, theY + theSrcRect.mHeight},
           {theX, theY + theSrcRect.mHeight},
           u0, v0, u1, v1,
           PackColor(theColor), theDrawMode,
           aHasClip, theClipRect);
}

void Renderer::BltMirror(Image *theImage,
                         float theX,
                         float theY,
                         const Rect &theSrcRect,
                         const Color &theColor,
                         int theDrawMode) {
  if (!CreateImageTexture(theImage)) {
    return;
  }

  const float aInvW = 1.0f / static_cast<float>(theImage->mWidth);
  const float aInvH = 1.0f / static_cast<float>(theImage->mHeight);
  const float u1 = static_cast<float>(theSrcRect.mX) * aInvW;
  const float v0 = static_cast<float>(theSrcRect.mY) * aInvH;
  const float u0 = static_cast<float>(theSrcRect.mX + theSrcRect.mWidth) * aInvW;
  const float v1 = static_cast<float>(theSrcRect.mY + theSrcRect.mHeight) * aInvH;

  const Rect aNoClip;
  EmitQuad(theImage->mGPUData->mTexID,
           {theX, theY},
           {theX + theSrcRect.mWidth, theY},
           {theX + theSrcRect.mWidth, theY + theSrcRect.mHeight},
           {theX, theY + theSrcRect.mHeight},
           u0, v0, u1, v1,
           PackColor(theColor), theDrawMode,
           false, aNoClip);
}

void Renderer::StretchBlt(Image *theImage,
                          const Rect &theDestRect,
                          const Rect &theSrcRect,
                          const Rect &theClipRect,
                          const Color &theColor,
                          int theDrawMode,
                          bool theMirror) {
  if (!CreateImageTexture(theImage)) {
    return;
  }

  const bool aHasClip = (theClipRect != mDestRect);
  const float aInvW = 1.0f / static_cast<float>(theImage->mWidth);
  const float aInvH = 1.0f / static_cast<float>(theImage->mHeight);
  float u0 = static_cast<float>(theSrcRect.mX) * aInvW;
  const float v0 = static_cast<float>(theSrcRect.mY) * aInvH;
  float u1 = static_cast<float>(theSrcRect.mX + theSrcRect.mWidth) * aInvW;
  const float v1 = static_cast<float>(theSrcRect.mY + theSrcRect.mHeight) * aInvH;

  if (theMirror) {
    std::swap(u0, u1);
  }

  EmitQuad(theImage->mGPUData->mTexID,
           {static_cast<float>(theDestRect.mX), static_cast<float>(theDestRect.mY)},
           {static_cast<float>(theDestRect.mX + theDestRect.mWidth), static_cast<float>(theDestRect.mY)},
           {static_cast<float>(theDestRect.mX + theDestRect.mWidth), static_cast<float>(theDestRect.mY + theDestRect.mHeight)},
           {static_cast<float>(theDestRect.mX), static_cast<float>(theDestRect.mY + theDestRect.mHeight)},
           u0, v0, u1, v1,
           PackColor(theColor), theDrawMode,
           aHasClip, theClipRect);
}

void Renderer::BltRotated(Image *theImage,
                          float theX,
                          float theY,
                          const Rect &theClipRect,
                          const Color &theColor,
                          int theDrawMode,
                          double theRot,
                          float theRotCenterX,
                          float theRotCenterY,
                          const Rect &theSrcRect) {
  if (!CreateImageTexture(theImage)) {
    return;
  }

  const bool aHasClip = (theClipRect != mDestRect);
  const auto aAngle = static_cast<float>(theRot);
  const float aSinVal = std::sin(aAngle);
  const float aCosVal = std::cos(aAngle);
  const glm::vec2 aCenter = {theRotCenterX + theX, theRotCenterY + theY};

  const glm::vec2 p0 = RotatePointAroundPivot({theX, theY}, aCenter, aSinVal, aCosVal);
  const glm::vec2 p1 = RotatePointAroundPivot({theX + theSrcRect.mWidth, theY}, aCenter, aSinVal, aCosVal);
  const glm::vec2 p2 = RotatePointAroundPivot({theX + theSrcRect.mWidth, theY + theSrcRect.mHeight}, aCenter, aSinVal, aCosVal);
  const glm::vec2 p3 = RotatePointAroundPivot({theX, theY + theSrcRect.mHeight}, aCenter, aSinVal, aCosVal);

  const float aInvW = 1.0f / static_cast<float>(theImage->mWidth);
  const float aInvH = 1.0f / static_cast<float>(theImage->mHeight);
  const float u0 = static_cast<float>(theSrcRect.mX) * aInvW;
  const float v0 = static_cast<float>(theSrcRect.mY) * aInvH;
  const float u1 = static_cast<float>(theSrcRect.mX + theSrcRect.mWidth) * aInvW;
  const float v1 = static_cast<float>(theSrcRect.mY + theSrcRect.mHeight) * aInvH;

  EmitQuad(theImage->mGPUData->mTexID,
           p0, p1, p2, p3,
           u0, v0, u1, v1,
           PackColor(theColor), theDrawMode,
           aHasClip, theClipRect);
}

void Renderer::BltTransformed(Image *theImage,
                              const Rect &theClipRect,
                              const Color &theColor,
                              int theDrawMode,
                              const Rect &theSrcRect,
                              const glm::mat3 &theTransform,
                              float theX,
                              float theY,
                              bool theCenter) {
  if (!CreateImageTexture(theImage)) {
    return;
  }

  const bool aHasClip = (theClipRect != mDestRect);
  const auto aWidth = static_cast<float>(theSrcRect.mWidth);
  const auto aHeight = static_cast<float>(theSrcRect.mHeight);

  const float ox = theCenter ? aWidth * 0.5f : 0.0f;
  const float oy = theCenter ? aHeight * 0.5f : 0.0f;

  const glm::vec2 p0 = glm::vec2(theTransform * glm::vec3(-ox, -oy, 1.0f)) + glm::vec2(theX, theY);
  const glm::vec2 dx = glm::vec2(theTransform[0]) * aWidth;
  const glm::vec2 dy = glm::vec2(theTransform[1]) * aHeight;
  const glm::vec2 p1 = p0 + dx;
  const glm::vec2 p2 = p1 + dy;
  const glm::vec2 p3 = p0 + dy;

  const float aInvW = 1.0f / static_cast<float>(theImage->mWidth);
  const float aInvH = 1.0f / static_cast<float>(theImage->mHeight);
  const float u0 = static_cast<float>(theSrcRect.mX) * aInvW;
  const float v0 = static_cast<float>(theSrcRect.mY) * aInvH;
  const float u1 = static_cast<float>(theSrcRect.mX + theSrcRect.mWidth) * aInvW;
  const float v1 = static_cast<float>(theSrcRect.mY + theSrcRect.mHeight) * aInvH;

  EmitQuad(theImage->mGPUData->mTexID,
           p0, p1, p2, p3,
           u0, v0, u1, v1,
           PackColor(theColor), theDrawMode,
           aHasClip, theClipRect);
}

void Renderer::BltQuad(Image *theImage,
                       std::span<const glm::vec2, 4> theCorners,
                       const Rect &theSrcRect,
                       const Color &theColor,
                       int theDrawMode) {
  if (!CreateImageTexture(theImage)) {
    return;
  }

  const float aInvW = 1.0f / static_cast<float>(theImage->mWidth);
  const float aInvH = 1.0f / static_cast<float>(theImage->mHeight);
  const float u0 = aInvW * static_cast<float>(theSrcRect.mX);
  const float v0 = aInvH * static_cast<float>(theSrcRect.mY);
  const float u1 = aInvW * static_cast<float>(theSrcRect.mX + theSrcRect.mWidth);
  const float v1 = aInvH * static_cast<float>(theSrcRect.mY + theSrcRect.mHeight);

  const Rect aNoClip;
  EmitQuad(theImage->mGPUData->mTexID,
           theCorners[0], theCorners[1], theCorners[2], theCorners[3],
           u0, v0, u1, v1,
           PackColor(theColor), theDrawMode,
           false, aNoClip);
}

void Renderer::DrawLine(
    double theStartX, double theStartY, double theEndX, double theEndY, const Color &theColor, int theDrawMode) {
  const uint32_t aColor = PackColor(theColor);
  const Rect aNoClip;
  Vertex *v = AddVertices(GL_LINES, 0, theDrawMode, false, aNoClip, 2);
  v[0].mPos = {static_cast<float>(theStartX), static_cast<float>(theStartY)};
  v[1].mPos = {static_cast<float>(theEndX), static_cast<float>(theEndY)};
  v[0].mColor = v[1].mColor = aColor;
}

void Renderer::FillRect(const Rect &theRect, const Color &theColor, int theDrawMode) {
  const Rect aNoClip;
  EmitQuad(0,
           {static_cast<float>(theRect.mX), static_cast<float>(theRect.mY)},
           {static_cast<float>(theRect.mX + theRect.mWidth), static_cast<float>(theRect.mY)},
           {static_cast<float>(theRect.mX + theRect.mWidth), static_cast<float>(theRect.mY + theRect.mHeight)},
           {static_cast<float>(theRect.mX), static_cast<float>(theRect.mY + theRect.mHeight)},
           0.0f, 0.0f, 0.0f, 0.0f,
           PackColor(theColor), theDrawMode,
           false, aNoClip);
}

void Renderer::DrawTrianglesTex(std::span<const TriVertexTriangle> theTriangles,
                                const Color &theColor,
                                int theDrawMode,
                                Image *theTexture,
                                float tx,
                                float ty) {
  if (theTriangles.empty()) {
    return;
  }

  if (!CreateImageTexture(theTexture)) {
    return;
  }

  const Rect aNoClip;
  Vertex *out = AddVertices(GL_TRIANGLES,
                            theTexture->mGPUData->mTexID,
                            theDrawMode,
                            false,
                            aNoClip,
                            static_cast<uint32_t>(theTriangles.size() * 3));

  for (const auto &aTriangle : theTriangles) {
    for (int v = 0; v < 3; ++v) {
      const TriVertex &tv = aTriangle[v];
      Color aVertColor = theColor;
      if (tv.mColor != 0) {
        aVertColor.mRed = static_cast<int>(MultiplyComponent(aVertColor.mRed, (tv.mColor >> 16u) & 0xFFu));
        aVertColor.mGreen = static_cast<int>(MultiplyComponent(aVertColor.mGreen, (tv.mColor >> 8u) & 0xFFu));
        aVertColor.mBlue = static_cast<int>(MultiplyComponent(aVertColor.mBlue, tv.mColor & 0xFFu));
        aVertColor.mAlpha = static_cast<int>(MultiplyComponent(aVertColor.mAlpha, (tv.mColor >> 24u) & 0xFFu));
      }
      out->mPos = {tv.x + tx, tv.y + ty};
      out->mTexCoord = {tv.u, tv.v};
      out->mColor = PackColor(aVertColor);
      out++;
    }
  }
}

void Renderer::BltRawTexture(TextureHandle theTexture,
                             int theTexWidth,
                             int theTexHeight,
                             const Rect &theDestRect,
                             const Rect &theSrcRect,
                             const Rect &theClipRect,
                             const Color &theColor,
                             int theDrawMode) {
  const bool aHasClip = (theClipRect != mDestRect);
  const float aInvW = 1.0f / static_cast<float>(theTexWidth);
  const float aInvH = 1.0f / static_cast<float>(theTexHeight);
  const float u0 = static_cast<float>(theSrcRect.mX) * aInvW;
  const float v0 = static_cast<float>(theSrcRect.mY) * aInvH;
  const float u1 = static_cast<float>(theSrcRect.mX + theSrcRect.mWidth) * aInvW;
  const float v1 = static_cast<float>(theSrcRect.mY + theSrcRect.mHeight) * aInvH;

  EmitQuad(theTexture,
           {static_cast<float>(theDestRect.mX), static_cast<float>(theDestRect.mY)},
           {static_cast<float>(theDestRect.mX + theDestRect.mWidth), static_cast<float>(theDestRect.mY)},
           {static_cast<float>(theDestRect.mX + theDestRect.mWidth), static_cast<float>(theDestRect.mY + theDestRect.mHeight)},
           {static_cast<float>(theDestRect.mX), static_cast<float>(theDestRect.mY + theDestRect.mHeight)},
           u0, v0, u1, v1,
           PackColor(theColor), theDrawMode,
           aHasClip, theClipRect);
}
