#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <SDL3/SDL_video.h>
#include <glad/glad.h>
#include <glm/glm.hpp>

#include "Color.hpp"
#include "Image.hpp"
#include "Rect.hpp"
#include "RenderingTypes.hpp"
#include "Shader.hpp"
#include "TriVertex.hpp"

inline constexpr int MAX_VERTICES = 16384;

namespace Sexy {
enum class BlendMode : int {
  BLENDMODE_NONE = 0,
  BLENDMODE_NORMAL,
  BLENDMODE_ADD,
  BLENDMODE_MULTIPLY,
  BLENDMODE_PREMULTIPLIED, // what is drawn was multiplied by its alpha, which is 0 for additive colors
};

enum class TextureUVWrapMode : int {
  UV_WRAP,
  UV_CLAMP,
};

// Images with few color gradients can use four bits per component.
inline constexpr uint32_t IMAGE_FLAG_USE_A4R4G4B4 = 0x0004u;

enum class PixelFormat : int {
  PIXEL_FORMAT_UNKNOWN = 0x0000,
  PIXEL_FORMAT_A8R8G8B8 = 0x0001,
  PIXEL_FORMAT_A4R4G4B4 = 0x0002,
};

enum class RendererError : int {
  ERROR_NONE,
  ERROR_VSYNC,
};

struct RenderingInfo {
  int mUsedVideoMemory;
  int mNumTextures;
};

// The texture of an image.
class TextureData {
public:
  GLuint mTexID = 0;
  bool mIsRenderTarget = false; // the texture belongs to an image that is drawn on
  int mWidth = 0;
  int mHeight = 0;
  int mBitsChangedCount = 0;
  int mTexMemSize = 0;
  PixelFormat mPixelFormat = PixelFormat::PIXEL_FORMAT_UNKNOWN;

  TextureData() = default;
  TextureData(const TextureData &) = delete;
  TextureData &operator=(const TextureData &) = delete;
  ~TextureData();

  // Makes the texture, or updates it if the image has changed.
  void Update(Image *theImage);

private:
  void Release();
};

struct Vertex {
  glm::vec2 mPos;
  glm::vec2 mTexCoord;
  uint32_t mColor; // RGBA with red in the lowest byte, see PackColor
  GLuint mTexture; // the place of the texture in its batch, and flags of the default shader
};

// Packs a color into a vertex color.
constexpr uint32_t PackColor(const Color &theColor) {
  return static_cast<uint32_t>(theColor.mRed) | static_cast<uint32_t>(theColor.mGreen) << 8u |
         static_cast<uint32_t>(theColor.mBlue) << 16u | static_cast<uint32_t>(theColor.mAlpha) << 24u;
}

// The vertices of a frame. Appended vertices are left uninitialized, since they are written right away.
class VertexArray {
public:
  VertexArray() = default;
  VertexArray(VertexArray &&theOther) noexcept
      : mData(std::move(theOther.mData)), mSize(std::exchange(theOther.mSize, 0)),
        mCapacity(std::exchange(theOther.mCapacity, 0)) {
  }
  VertexArray &operator=(VertexArray &&theOther) noexcept {
    mData = std::move(theOther.mData);
    mSize = std::exchange(theOther.mSize, 0);
    mCapacity = std::exchange(theOther.mCapacity, 0);
    return *this;
  }

  std::span<Vertex> Append(size_t theCount) {
    if (mSize + theCount > mCapacity) {
      Grow(mSize + theCount);
    }
    const std::span<Vertex> aVertices(mData.get() + mSize, theCount);
    mSize += theCount;
    return aVertices;
  }
  void Reserve(size_t theCapacity) {
    if (theCapacity > mCapacity) {
      Grow(theCapacity);
    }
  }
  void Clear() {
    mSize = 0;
  }
  size_t Size() const {
    return mSize;
  }
  const Vertex *Data() const {
    return mData.get();
  }

private:
  void Grow(size_t theMinCapacity) {
    const size_t aCapacity = std::max(theMinCapacity, mCapacity * 2);
    std::unique_ptr<Vertex[]> aData = std::make_unique_for_overwrite<Vertex[]>(aCapacity);
    std::copy_n(mData.get(), mSize, aData.get());
    mData = std::move(aData);
    mCapacity = aCapacity;
  }

  std::unique_ptr<Vertex[]> mData;
  size_t mSize = 0;
  size_t mCapacity = 0;
};

// Vertices that are drawn at once. The default shader takes each of them from any of several textures.
struct GLDrawBatch {
  static constexpr size_t MAX_TEXTURES = 16; // as many as OpenGL 3.3 guarantees

  struct Texture {
    GLuint mID = 0;
    GLuint mSampler = 0;

    bool operator==(const Texture &) const = default;
  };

  // What has to be the same for all vertices
  struct State {
    GLenum mPrimitiveType = GL_TRIANGLES;
    BlendMode mBlendMode = BlendMode::BLENDMODE_NORMAL;
    Shader *mShader = nullptr; // null for the default one
    bool mHasClipRect = false;
    Rect mClipRect;
  };

  State mState;
  std::array<Texture, MAX_TEXTURES> mTextures;
  size_t mNumTextures = 0;
  uint32_t mFirstVertex = 0;
  uint32_t mVertexCount = 0;

  bool HasState(const State &theState) const {
    return mState.mPrimitiveType == theState.mPrimitiveType && mState.mBlendMode == theState.mBlendMode &&
           mState.mShader == theState.mShader && mState.mHasClipRect == theState.mHasClipRect &&
           (!theState.mHasClipRect || mState.mClipRect == theState.mClipRect);
  }
  // Returns where a texture is, which is added if there is room for it, or -1.
  int FindTexture(const Texture &theTexture);
};

class SexyAppBase;

class Renderer {
public:
  SexyAppBase *mApp;
  int mWidth;
  int mHeight;
  Rect mPresentationRect;
  Rect mDestRect; // covers the image that is drawn on
  bool mSceneBegun = false;
  int mRefreshRate = 0;
  bool mTriedToSetVSync = false;
  int mMillisecondsPerFrame = 0;

  // The images that have textures or are drawn on
  using ImageSet = std::set<Image *>;
  ImageSet mImageSet;

  std::recursive_mutex mCritSect;

  std::unique_ptr<Image> mScreenImage;

  TextureUVWrapMode mCurrentUVWrapMode = TextureUVWrapMode::UV_CLAMP;

  std::unique_ptr<Shader> mDefaultShader;
  std::vector<std::unique_ptr<Shader>> mCustomShaders;
  // The shader in use, or null for the default one. Not owned. It is made for one texture, whose colors are not multiplied
  // by its alpha, as is what it returns.
  Shader *mCurrentShader = nullptr;

  static bool gRenderingPreDrawError;

  GLuint mVAO = 0;
  GLuint mVBO = 0;
  size_t mVBOCapacity = 0;
  GLuint mFBO = 0;
  GLuint mFBOTexture = 0;
  SDL_GLContext mContext = nullptr;

  VertexArray mBatchVertices;
  std::vector<GLDrawBatch> mDrawBatches;

  GLuint mSamplerWrap = 0;
  GLuint mSamplerClamp = 0;

  // For shaders that only need a fragment shader
  static const char *const DEFAULT_VERTEX_SHADER;

  static int gGLTextureCount;
  static uint64_t gGLUsedMemoryCount;

private:
  // The state of the pipeline while the batches of a frame are drawn.
  struct DrawState {
    glm::mat4 mProjection{};
    bool mFlipClipRect = true;
    const Shader *mShader = nullptr;
    std::optional<BlendMode> mBlendMode;
    std::array<GLDrawBatch::Texture, GLDrawBatch::MAX_TEXTURES> mTextures;
    bool mScissorEnabled = false;
    Rect mScissorRect;
  };
  void UploadVertices();
  void ApplyBatchShader(DrawState &theState, const GLDrawBatch &theBatch) const;
  static void ApplyBatchBlendMode(DrawState &theState, const GLDrawBatch &theBatch);
  static void ApplyBatchTextures(DrawState &theState, const GLDrawBatch &theBatch);
  void ApplyBatchScissor(DrawState &theState, const GLDrawBatch &theBatch) const;
  void DrawBatches(const glm::mat4 &theProjection, bool theFlipClipRect);
  void CreateScreenImage();
  void FlushToImage(Image &theImage);
  void Present() const;

  void CreateFBO();
  // Adds vertices, whose mTexture is set.
  Vertex *AddVertices(GLenum thePrimitiveType,
                      GLuint theTextureID,
                      int theDrawMode,
                      bool theHasClipRect,
                      const Rect &theClipRect,
                      uint32_t theVertexCount);
  void EmitQuad(GLuint theTextureID,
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
                const Rect &theClipRect);

public:
  explicit Renderer(SexyAppBase *theApp);
  ~Renderer();

  // Calls theDraw with the functions below drawing on theDest.
  template <typename TDraw>
  void DrawOn(Image &theDest, TDraw theDraw) {
    if (&theDest == mScreenImage.get()) {
      theDraw();
      return;
    }

    VertexArray aScreenVertices = std::exchange(mBatchVertices, {});
    std::vector<GLDrawBatch> aScreenBatches = std::exchange(mDrawBatches, {});
    const Rect aScreenRect = std::exchange(mDestRect, Rect(0, 0, theDest.mWidth, theDest.mHeight));
    theDraw();
    FlushToImage(theDest);
    mBatchVertices = std::move(aScreenVertices);
    mDrawBatches = std::move(aScreenBatches);
    mDestRect = aScreenRect;
  }

  // Keeps track of an image that has something to delete before the OpenGL context.
  void AddImage(Image *theImage);
  void RemoveImage(Image *theImage);

  Image *GetScreenImage() const {
    return mScreenImage.get();
  }

  static BlendMode ChooseBlendMode(int theBlendMode);

  bool InitGLContext();
  bool InitBuffers();

  // Returns null if it can't be compiled. The renderer owns the shader, to make it again when the OpenGL context is.
  Shader *CreateShader(const std::string &theVertShader, const std::string &theFragShader);

  std::vector<uint32_t> CaptureFrameBuffer() const;

  void Cleanup();

  bool Redraw(Rect *theClipRect);

  static RenderingInfo GetRenderingInfo();

  void UpdateViewport();
  bool Init();
  RendererError UpdateVSync() const;

  bool CreateImageTexture(Image *theImage);

  void Blt(Image *theImage,
           float theX,
           float theY,
           const Rect &theSrcRect,
           const Color &theColor,
           int theDrawMode);
  void BltClipF(Image *theImage,
                float theX,
                float theY,
                const Rect &theSrcRect,
                const Rect &theClipRect,
                const Color &theColor,
                int theDrawMode);
  void BltMirror(Image *theImage,
                 float theX,
                 float theY,
                 const Rect &theSrcRect,
                 const Color &theColor,
                 int theDrawMode);
  void StretchBlt(Image *theImage,
                  const Rect &theDestRect,
                  const Rect &theSrcRect,
                  const Rect &theClipRect,
                  const Color &theColor,
                  int theDrawMode,
                  bool theMirror = false);
  void BltRotated(Image *theImage,
                  float theX,
                  float theY,
                  const Rect &theClipRect,
                  const Color &theColor,
                  int theDrawMode,
                  double theRot,
                  float theRotCenterX,
                  float theRotCenterY,
                  const Rect &theSrcRect);
  void BltTransformed(Image *theImage,
                      const Rect &theClipRect,
                      const Color &theColor,
                      int theDrawMode,
                      const Rect &theSrcRect,
                      const glm::mat3 &theTransform,
                      float theX = 0,
                      float theY = 0,
                      bool theCenter = false);
  // Draws theSrcRect of theImage on a quad whose corners are its top left, top right, bottom right and bottom left.
  void BltQuad(Image *theImage,
               std::span<const glm::vec2, 4> theCorners,
               const Rect &theSrcRect,
               const Color &theColor,
               int theDrawMode);
  void DrawLine(
      double theStartX, double theStartY, double theEndX, double theEndY, const Color &theColor, int theDrawMode);
  void FillRect(const Rect &theRect, const Color &theColor, int theDrawMode);
  void DrawTrianglesTex(std::span<const TriVertexTriangle> theTriangles,
                        const Color &theColor,
                        int theDrawMode,
                        Image *theTexture,
                        float tx = 0,
                        float ty = 0);

  void BltRawTexture(TextureHandle theTexture,
                     int theTexWidth,
                     int theTexHeight,
                     const Rect &theDestRect,
                     const Rect &theSrcRect,
                     const Rect &theClipRect,
                     const Color &theColor,
                     int theDrawMode);

  static glm::vec2 RotatePointAroundPivot(const glm::vec2 &thePoint, const glm::vec2 &theCenter, float theSinValue, float theCosValue) {
    glm::vec2 const aTranslation = thePoint - theCenter;
    return {aTranslation.x * theCosValue - aTranslation.y * theSinValue + theCenter.x,
            aTranslation.x * theSinValue + aTranslation.y * theCosValue + theCenter.y};
  }
};
} // namespace Sexy
