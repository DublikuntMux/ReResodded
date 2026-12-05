#include "Gui.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <format>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>
#include <imgui_stdlib.h>
#include <stb_image.h>

#include "Definitions.hpp"
#include "FontBuilder.hpp"
#include "Pak.hpp"
#include "Resources.hpp"
#include "SexyAppFramework/Renderer.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/Window.hpp"
#include "TodLib/Definition.hpp"
#include "Tools/Files.hpp"
#include "Tools/Xml.hpp"

namespace Tools {
namespace {

struct DialogResult {
  std::mutex mMutex;
  std::string *mTarget{};
  std::string mPath;
  bool mDone = false;
};

std::shared_ptr<DialogResult> gDialog;
SDL_Window *gWindow = nullptr;

void SDLCALL FileSelected(void *theContext, const char *const *theFiles, int /*theFilter*/) {
  const std::unique_ptr<std::shared_ptr<DialogResult>> aHandle(static_cast<std::shared_ptr<DialogResult> *>(theContext));
  // SDL calls dialog callbacks on a background thread on some platforms.
  const std::scoped_lock aLock((*aHandle)->mMutex);
  if (theFiles && *theFiles) {
    (*aHandle)->mPath = *theFiles;
  }
  (*aHandle)->mDone = true;
}

void ReceiveDialog() {
  auto const aDialog = gDialog;
  if (!aDialog) {
    return;
  }
  const std::scoped_lock aLock(aDialog->mMutex);
  if (aDialog->mDone) {
    if (!aDialog->mPath.empty()) {
      *aDialog->mTarget = std::move(aDialog->mPath);
    }
    gDialog.reset();
  }
}

struct Texture {
  GLuint mId = 0;
  int mWidth{};
  int mHeight{};

  ~Texture() {
    glDeleteTextures(1, &mId);
  }
  Texture() = default;
  Texture(const Texture &) = delete;
  Texture &operator=(const Texture &) = delete;

  void Open(const fs::path &theFile) {
    const auto aFile = ReadFile(theFile);
    if (aFile.size() > std::numeric_limits<int>::max()) {
      throw std::runtime_error("PNG is too large to preview");
    }
    int aChannels = 0;
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> aPixels(
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
        stbi_load_from_memory(reinterpret_cast<const stbi_uc *>(aFile.data()), static_cast<int>(aFile.size()),
                              &mWidth, &mHeight, &aChannels, 4),
        stbi_image_free);
    if (!aPixels) {
      throw std::runtime_error(std::format("Cannot decode '{}'", theFile.string()));
    }
    if (aChannels == 1) {
      const auto aSize = static_cast<size_t>(mWidth) * mHeight * 4;
      for (size_t i = 0; i < aSize; i += 4) {
        aPixels.get()[i + 3] = aPixels.get()[i];
        aPixels.get()[i] = 255;
        aPixels.get()[i + 1] = 255;
        aPixels.get()[i + 2] = 255;
      }
    }
    if (mId == 0u) {
      glGenTextures(1, &mId);
    }
    glBindTexture(GL_TEXTURE_2D, mId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, mWidth, mHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, aPixels.get());
  }
};

struct FontTab {
  FontBuildOptions mOptions;
  FontBuildResult mResult;
  std::string mSubsets = "ascii,latin1";
  std::string mRanges;
  std::string mCharsFile;
  std::string mStatus;
  Texture mAtlas;
  Texture mOutline;
  bool mShowOutline = false;
  float mZoom = 1.0f;

  std::string Build() {
    auto anOptions = mOptions;
    if (!mSubsets.empty()) {
      AddFontSubsets(anOptions, mSubsets);
    }
    std::istringstream aRanges(mRanges);
    for (std::string aRange; aRanges >> aRange;) {
      AddFontRange(anOptions, aRange);
    }
    if (!mCharsFile.empty()) {
      anOptions.mCustomChars += ReadFile(mCharsFile);
    }
    FontBuildResult aResult;
    std::string anError;
    if (!BuildPopCapFont(anOptions, &aResult, anError)) {
      throw std::runtime_error(anError);
    }
    mAtlas.Open(aResult.mMainImagePath);
    if (!aResult.mOutlineImagePath.empty()) {
      mOutline.Open(aResult.mOutlineImagePath);
    }
    mResult = std::move(aResult);
    return std::format("Wrote {} and {}{}{}", mResult.mDescriptorPath, mResult.mMainImagePath,
                       mResult.mOutlineImagePath.empty() ? "" : ", ", mResult.mOutlineImagePath);
  }

  void Draw() {
    const auto aWidth = ImGui::GetContentRegionAvail().x;
    ImGui::BeginChild("Font options", ImVec2(std::min(460.0f, aWidth * 0.5f), 0), ImGuiChildFlags_Borders);
    PathInput("Font", mOptions.mFontPath);
    PathInput("Output base", mOptions.mOutputBase, Picker::Save);
    ImGui::InputInt("Point size", &mOptions.mPointSize);
    ImGui::InputInt("DPI", &mOptions.mDpi);
    ImGui::InputInt("Face index", &mOptions.mFaceIndex);
    ImGui::InputText("Subsets", &mSubsets);
    ImGui::SetItemTooltip("Comma-separated: ascii, latin1, latin-ext, cyrillic, greek, punctuation, all");
    ImGui::InputText("Unicode ranges", &mRanges);
    ImGui::SetItemTooltip("Separate ranges with spaces, for example U+0410-U+044F U+2000-U+206F");
    ImGui::InputTextMultiline("Characters", &mOptions.mCustomChars, ImVec2(0, 75));
    PathInput("Characters file", mCharsFile);
    ImGui::Checkbox("Bold", &mOptions.mBold);
    ImGui::SameLine();
    ImGui::Checkbox("Italic", &mOptions.mItalic);
    ImGui::Checkbox("Antialiasing", &mOptions.mAntialias);
    ImGui::SameLine();
    ImGui::Checkbox("Kerning", &mOptions.mKerning);
    ImGui::InputFloat("Outline", &mOptions.mOutline, 0.5f, 1.0f, "%.2f");
    ImGui::InputFloat("Outline blur", &mOptions.mOutlineBlur, 0.25f, 1.0f, "%.2f");
    ImGui::SliderFloat("Outline alpha", &mOptions.mOutlineAlpha, 0.0f, 1.0f, "%.2f");
    std::array<int, 2> aShadowOffset = {mOptions.mShadowOffsetX, mOptions.mShadowOffsetY};
    if (ImGui::InputInt2("Shadow offset", aShadowOffset.data())) {
      mOptions.mShadowOffsetX = aShadowOffset[0];
      mOptions.mShadowOffsetY = aShadowOffset[1];
    }
    ImGui::InputInt("Padding", &mOptions.mPadding);
    ImGui::InputInt("Max atlas width", &mOptions.mMaxAtlasWidth);
    ImGui::InputInt("Line spacing", &mOptions.mLineSpacingOffset);
    int aFormat = static_cast<int>(mOptions.mImageFormat);
    if (ImGui::Combo("PNG format", &aFormat, "Alpha\0RGBA\0")) {
      mOptions.mImageFormat = static_cast<FontImageFormat>(aFormat);
    }
    if (ImGui::Button("Build atlas")) {
      GuiAction(mStatus, [&] { return Build(); });
    }
    ShowStatus(mStatus);
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("Atlas", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
    if (mAtlas.mId != 0) {
      const auto aMetrics = std::format("{} × {} pixels · {} glyphs · {} kerning pairs", mResult.mAtlasWidth,
                                        mResult.mAtlasHeight, mResult.mGlyphCount, mResult.mKerningCount);
      ImGui::TextUnformatted(aMetrics.c_str());
      if (!mResult.mOutlineImagePath.empty()) {
        ImGui::Checkbox("Outline atlas", &mShowOutline);
      }
      ImGui::SliderFloat("Zoom", &mZoom, 0.25f, 4.0f, "%.2fx");
      const auto &aTexture = mShowOutline && !mResult.mOutlineImagePath.empty() ? mOutline : mAtlas;
      ImGui::Image(static_cast<ImTextureID>(aTexture.mId), ImVec2(aTexture.mWidth * mZoom, aTexture.mHeight * mZoom));
    }
    ImGui::EndChild();
  }
};

struct PakPanel {
  std::string mFolder;
  std::string mArchive;
  std::string mPassword;
  std::string mStatus;
  bool mDefault = true;

  void Draw(bool thePack) {
    ImGui::PushID(thePack ? "Pack" : "Extract");
    ImGui::SeparatorText(thePack ? "Pack archive" : "Extract archive");
    PathInput(thePack ? "Source folder" : "Destination folder", mFolder, Picker::Folder);
    PathInput("PAK file", mArchive, thePack ? Picker::Save : Picker::Open);
    ImGui::Checkbox("Default password (0xF7)", &mDefault);
    ImGui::BeginDisabled(mDefault);
    ImGui::InputText("Password", &mPassword, ImGuiInputTextFlags_Password);
    ImGui::EndDisabled();
    if (ImGui::Button(thePack ? "Pack" : "Extract")) {
      GuiAction(mStatus, [&] {
        const auto aPassword = mDefault ? DEFAULT_PASSWORD : std::string_view(mPassword);
        const auto aCount = thePack ? Pack(mFolder, mArchive, aPassword) : Extract(mArchive, mFolder, aPassword);
        return std::format("{} file(s) {}", aCount, thePack ? "packed" : "extracted");
      });
    }
    ShowStatus(mStatus);
    ImGui::PopID();
  }
};

std::string NodeLabel(const XmlNode &theNode) {
  const auto anId = theNode.Attribute("id");
  if (theNode.mName == "Resources") {
    return anId.empty() ? "Unnamed group" : std::string(anId);
  }
  if (theNode.mName == "SetDefaults") {
    return std::format("SetDefaults · {}", theNode.Attribute("idprefix"));
  }
  return std::format("{} · {}", theNode.mName, anId.empty() ? theNode.Attribute("path") : anId);
}

struct ResourceTab {
  XmlNode mManifest{.mName = "ResourceManifest"};
  std::string mPath = ProjectPath("assets/properties/resources.xml").string();
  std::string mOutput = "Resources";
  ResourceOptions mOptions{.mResodded = true};
  std::string mStatus;
  std::string mProperty;
  int mGroup = -1;
  int mItem = -1;

  void DrawTree() {
    if (ImGui::Button("Add group")) {
      auto &aGroups = mManifest.mChildren;
      aGroups.push_back({.mName = "Resources", .mAttributes = {{"id", std::format("Group{}", aGroups.size() + 1)}}});
      mGroup = static_cast<int>(aGroups.size()) - 1;
      mItem = -1;
    }
    for (size_t i = 0; i < mManifest.mChildren.size(); ++i) {
      const auto &aGroup = mManifest.mChildren[i];
      if (aGroup.mName != "Resources") {
        continue;
      }
      ImGui::PushID(static_cast<int>(i));
      const bool aSelected = mGroup == static_cast<int>(i);
      const auto aTreeFlags = static_cast<ImGuiTreeNodeFlags>(
          static_cast<unsigned>(ImGuiTreeNodeFlags_OpenOnArrow) |
          static_cast<unsigned>(aSelected && mItem == -1 ? ImGuiTreeNodeFlags_Selected : 0));
      const bool anOpen = ImGui::TreeNodeEx(NodeLabel(aGroup).c_str(), aTreeFlags);
      if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
        mGroup = static_cast<int>(i);
        mItem = -1;
      }
      if (anOpen) {
        for (size_t j = 0; j < aGroup.mChildren.size(); ++j) {
          const auto &anItem = aGroup.mChildren[j];
          if (anItem.mName == "#comment") {
            continue;
          }
          ImGui::PushID(static_cast<int>(j));
          if (ImGui::Selectable(NodeLabel(anItem).c_str(), aSelected && mItem == static_cast<int>(j))) {
            mGroup = static_cast<int>(i);
            mItem = static_cast<int>(j);
          }
          ImGui::PopID();
        }
        ImGui::TreePop();
      }
      ImGui::PopID();
    }
  }

  void AddItem(XmlNode &theGroup, std::string_view theType) {
    XmlNode aNode{.mName = std::string(theType)};
    if (theType == "SetDefaults") {
      aNode.mAttributes = {{"path", ""}, {"idprefix", ""}};
    } else {
      aNode.mAttributes = {{"id", std::format("{}{}", theType, theGroup.mChildren.size() + 1)}, {"path", ""}};
    }
    auto const anInsert = mItem < 0 ? theGroup.mChildren.end() : theGroup.mChildren.begin() + mItem + 1;
    mItem = static_cast<int>(anInsert - theGroup.mChildren.begin());
    theGroup.mChildren.insert(anInsert, std::move(aNode));
  }

  void EditProperties(XmlNode &theNode) {
    int aRemove = -1;
    for (size_t i = 0; i < theNode.mAttributes.size(); ++i) {
      auto &[aName, aValue] = theNode.mAttributes[i];
      ImGui::PushID(static_cast<int>(i));
      ImGui::InputText(aName.c_str(), &aValue);
      if (aName != "id" || theNode.mName != "Resources") {
        ImGui::SameLine();
        if (ImGui::SmallButton("Remove")) {
          aRemove = static_cast<int>(i);
        }
      }
      ImGui::PopID();
    }
    if (aRemove >= 0) {
      theNode.mAttributes.erase(theNode.mAttributes.begin() + aRemove);
    }
    if (theNode.mName == "Resources") {
      return;
    }
    ImGui::InputText("Attribute name", &mProperty);
    ImGui::SameLine();
    if (ImGui::Button("Add attribute") && !mProperty.empty()) {
      const bool anExists = std::ranges::any_of(theNode.mAttributes, [&](const auto &theEntry) { return theEntry.first == mProperty; });
      if (!anExists && mProperty.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") == std::string::npos) {
        theNode.mAttributes.emplace_back(std::exchange(mProperty, {}), "");
      }
    }
    std::string_view aSuggested;
    if (theNode.mName == "Image") {
      aSuggested = "cols rows alphaimage alphagrid alphacolor noalpha minsubdivide nopal variant nobits nobits2d nobits3d ddsurface a4r4g4b4 a8r8g8b8 anim framedelay begindelay enddelay perframedelay framemap";
    } else if (theNode.mName == "Sound") {
      aSuggested = "volume pan";
    } else if (theNode.mName == "Font") {
      aSuggested = "size bold italic shadow underline tags";
    } else if (theNode.mName == "Particle" || theNode.mName == "Reanim") {
      aSuggested = "id path";
    } else {
      aSuggested = "path idprefix";
    }
    if (ImGui::BeginCombo("Known attributes", "")) {
      std::istringstream aList{std::string(aSuggested)};
      for (std::string anAttribute; aList >> anAttribute;) {
        const bool anExists = std::ranges::any_of(theNode.mAttributes, [&](const auto &theEntry) { return theEntry.first == anAttribute; });
        if (!anExists && ImGui::Selectable(anAttribute.c_str())) {
          theNode.mAttributes.emplace_back(std::move(anAttribute), "");
        }
      }
      ImGui::EndCombo();
    }
  }

  void DrawInspector() {
    if (mGroup < 0) {
      return;
    }
    auto &aGroup = mManifest.mChildren[mGroup];
    if (ImGui::Button("Add resource")) {
      ImGui::OpenPopup("Resource type");
    }
    if (ImGui::BeginPopup("Resource type")) {
      for (const char *aType : {"Image", "Sound", "Font", "Particle", "Reanim", "SetDefaults"}) {
        if (ImGui::MenuItem(aType)) {
          AddItem(aGroup, aType);
        }
      }
      ImGui::EndPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button(mItem < 0 ? "Delete group" : "Delete item")) {
      if (mItem < 0) {
        mManifest.mChildren.erase(mManifest.mChildren.begin() + mGroup);
        mGroup = -1;
      } else {
        aGroup.mChildren.erase(aGroup.mChildren.begin() + mItem);
        mItem = -1;
      }
      return;
    }
    if (mItem >= 0) {
      ImGui::SameLine();
      if (ImGui::Button("Move up") && mItem > 0) {
        std::swap(aGroup.mChildren[mItem], aGroup.mChildren[mItem - 1]);
        --mItem;
      }
      ImGui::SameLine();
      if (ImGui::Button("Move down") && mItem + 1 < static_cast<int>(aGroup.mChildren.size())) {
        std::swap(aGroup.mChildren[mItem], aGroup.mChildren[mItem + 1]);
        ++mItem;
      }
    }
    auto &aNode = mItem < 0 ? aGroup : aGroup.mChildren[mItem];
    const auto aTitle = NodeLabel(aNode);
    ImGui::SeparatorText(aTitle.c_str());
    EditProperties(aNode);
  }

  static int ParsePositiveInt(std::string_view theText) {
    if (theText.empty()) {
      return 1;
    }
    try {
      return std::max(1, ParseInt(theText));
    } catch (...) {
      return 1;
    }
  }

  fs::path ResolveAssetRoot() const {
    if (!mPath.empty()) {
      std::error_code anEc;
      const fs::path aManifestPath = fs::absolute(fs::path(mPath), anEc);
      auto aDir = anEc ? fs::path(mPath).parent_path() : aManifestPath.parent_path();
      if (!aDir.empty()) {
        if (aDir.filename() == "properties" && !aDir.parent_path().empty() && fs::is_directory(aDir.parent_path(), anEc)) {
          return aDir.parent_path();
        }
        if (fs::is_directory(aDir, anEc)) {
          return aDir;
        }
      }
    }
    return ProjectPath("assets");
  }

  ResourcePreviewSpec BuildPreviewSpec() const {
    ResourcePreviewSpec aSpec;
    aSpec.mAssetRoot = ResolveAssetRoot();
    if (mGroup < 0 || mItem < 0 || mGroup >= static_cast<int>(mManifest.mChildren.size())) {
      return aSpec;
    }
    std::string aPathPrefix;
    std::string anIdPrefix;
    for (int g = 0; g <= mGroup; ++g) {
      const auto &aGroup = mManifest.mChildren[g];
      if (aGroup.mName != "Resources") {
        continue;
      }
      const int anEnd = g == mGroup ? std::min(mItem, static_cast<int>(aGroup.mChildren.size())) : static_cast<int>(aGroup.mChildren.size());
      for (int i = 0; i < anEnd; ++i) {
        const auto &aChild = aGroup.mChildren[i];
        if (aChild.mName == "SetDefaults") {
          for (const auto &[aKey, aVal] : aChild.mAttributes) {
            if (aKey == "path") {
              aPathPrefix = aVal;
              std::ranges::replace(aPathPrefix, '\\', '/');
              if (!aPathPrefix.empty() && !aPathPrefix.ends_with('/')) {
                aPathPrefix += '/';
              }
            } else if (aKey == "idprefix") {
              anIdPrefix = aVal;
            }
          }
        }
      }
    }
    const auto &aGroup = mManifest.mChildren[mGroup];
    if (mItem >= static_cast<int>(aGroup.mChildren.size())) {
      return aSpec;
    }
    const auto &aNode = aGroup.mChildren[mItem];
    std::string aRelPath(aNode.Attribute("path"));
    std::ranges::replace(aRelPath, '\\', '/');
    std::string aFullPath;
    if (!aRelPath.empty()) {
      aFullPath = aRelPath.starts_with('!') ? aRelPath.substr(1) : aPathPrefix + aRelPath;
    }
    aSpec.mPath = aFullPath;
    const auto anItemId = aNode.Attribute("id");
    aSpec.mResourceId = anIdPrefix + (anItemId.empty() ? fs::path(aFullPath).stem().string() : std::string(anItemId));
    aSpec.mCols = ParsePositiveInt(aNode.Attribute("cols"));
    aSpec.mRows = ParsePositiveInt(aNode.Attribute("rows"));
    if (const auto anAlpha = aNode.Attribute("alphaimage"); !anAlpha.empty()) {
      std::string anAlphaPath(anAlpha);
      std::ranges::replace(anAlphaPath, '\\', '/');
      aSpec.mAlphaImagePath = anAlphaPath.starts_with('!') ? anAlphaPath.substr(1) : aPathPrefix + anAlphaPath;
    }

    const auto anExt = aSpec.mPath.extension().string();
    const auto aStemExt = aSpec.mPath.stem().extension().string();
    if (aNode.mName == "Particle" || anExt == ".xml" || (anExt == ".compiled" && aStemExt == ".xml")) {
      aSpec.mKind = ResourcePreviewKind::Particle;
    } else if (aNode.mName == "Reanim" || anExt == ".reanim" || (anExt == ".compiled" && aStemExt == ".reanim")) {
      aSpec.mKind = ResourcePreviewKind::Reanim;
    } else if (aNode.mName == "Image") {
      aSpec.mKind = ResourcePreviewKind::Image;
    }
    return aSpec;
  }

  void Draw(EffectEditors &theEffects) {
    PathInput("Manifest path", mPath);
    if (ImGui::Button("Open")) {
      GuiAction(mStatus, [&] {
        mManifest = LoadManifest(mPath);
        mGroup = mItem = -1;
        return std::format("Opened {}", mPath);
      });
    }
    ImGui::SameLine();
    if (ImGui::Button("New")) {
      mManifest = {.mName = "ResourceManifest"};
      mGroup = mItem = -1;
      mStatus.clear();
    }
    ImGui::SameLine();
    if (ImGui::Button("Save")) {
      GuiAction(mStatus, [&] {
        SaveManifest(mPath, mManifest);
        return std::format("Saved {}", mPath);
      });
    }
    PathInput("Source output base", mOutput, Picker::Save);
    if (ImGui::CollapsingHeader("Generation options")) {
      ImGui::Checkbox("Resodded format (.hpp, scoped IDs)", &mOptions.mResodded);
      ImGui::InputText("Function prefix", &mOptions.mPrefix);
      ImGui::InputText("Header include override", &mOptions.mHeader);
      ImGui::InputText("Manager include override", &mOptions.mManager);
    }
    if (ImGui::Button("Generate source")) {
      GuiAction(mStatus, [&] {
        GenerateResources(mManifest, mOutput, mOptions);
        return std::format("Generated source files at {}", mOutput);
      });
    }
    ShowStatus(mStatus);

    if (ImGui::BeginTable("Resource workspace", 3, ImGuiTableFlags_Resizable)) {
      ImGui::TableSetupColumn("Resource tree", ImGuiTableColumnFlags_WidthStretch, 0.9f);
      ImGui::TableSetupColumn("Resource properties", ImGuiTableColumnFlags_WidthStretch, 0.95f);
      ImGui::TableSetupColumn("Inline preview", ImGuiTableColumnFlags_WidthStretch, 1.15f);
      ImGui::TableNextColumn();
      ImGui::BeginChild("Resource tree", ImVec2(0, 0), ImGuiChildFlags_Borders);
      DrawTree();
      ImGui::EndChild();
      ImGui::TableNextColumn();
      ImGui::BeginChild("Resource properties", ImVec2(0, 0), ImGuiChildFlags_Borders);
      DrawInspector();
      ImGui::EndChild();
      ImGui::TableNextColumn();
      ImGui::BeginChild("Resource preview", ImVec2(0, 0), ImGuiChildFlags_Borders);
      theEffects.ResourcePreview(BuildPreviewSpec());
      ImGui::EndChild();
      ImGui::EndTable();
    }
  }
};

struct ReanimTab {
  std::string mInput;
  std::string mOutput;
  std::string mStatus;
  bool mBatch = false;
  Definition mDefinition{REANIMATOR_DEF_MAP};
  int mSelectedTrack = -1;

  void Draw() {
    ImGui::Checkbox("Batch directory", &mBatch);
    PathInput("Input", mInput, mBatch ? Picker::Folder : Picker::Open);
    PathInput("Output", mOutput, mBatch ? Picker::Folder : Picker::Save);
    for (const bool aCompile : {true, false}) {
      if (ImGui::Button(aCompile ? "Compile" : "Decompile")) {
        GuiAction(mStatus, [&] {
          return std::format("Converted {} file(s)", ConvertDefinitions("reanim", aCompile, mInput, mOutput));
        });
      }
      ImGui::SameLine();
    }
    if (ImGui::Button("Inspect file")) {
      GuiAction(mStatus, [&] {
        mDefinition = LoadDefinition(mInput, REANIMATOR_DEF_MAP);
        mSelectedTrack = -1;
        return std::format("Opened {}", mInput);
      });
    }
    ShowStatus(mStatus);
    const auto &aTracks = mDefinition.Get<Definitions>("track");
    if (aTracks.empty()) {
      return;
    }
    ImGui::Text("%.3g FPS · %zu tracks", static_cast<double>(mDefinition.Get<float>("fps")), aTracks.size());
    ImGui::BeginChild("Tracks", ImVec2(ImGui::GetContentRegionAvail().x * 0.35f, 0), ImGuiChildFlags_Borders);
    for (size_t i = 0; i < aTracks.size(); ++i) {
      const auto &aTrack = aTracks[i];
      const auto aName = std::format("{}  ·  {} frames##{}", aTrack.Get<std::string>("name"),
                                     aTrack.Get<Definitions>("t").size(), i);
      if (ImGui::Selectable(aName.c_str(), mSelectedTrack == static_cast<int>(i))) {
        mSelectedTrack = static_cast<int>(i);
      }
    }
    ImGui::EndChild();
    if (mSelectedTrack < 0) {
      return;
    }
    ImGui::SameLine();
    ImGui::BeginChild("Frames", ImVec2(0, 0), ImGuiChildFlags_Borders);
    const auto aTableFlags = static_cast<ImGuiTableFlags>(
        static_cast<unsigned>(ImGuiTableFlags_RowBg) | static_cast<unsigned>(ImGuiTableFlags_BordersInnerV) |
        static_cast<unsigned>(ImGuiTableFlags_ScrollY));
    if (ImGui::BeginTable("Frame references", 4, aTableFlags)) {
      for (const char *aColumn : {"Frame", "Image", "Font", "Text"}) {
        ImGui::TableSetupColumn(aColumn);
      }
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableHeadersRow();
      const auto &aFrames = aTracks[mSelectedTrack].Get<Definitions>("t");
      ImGuiListClipper aClipper;
      aClipper.Begin(static_cast<int>(aFrames.size()));
      while (aClipper.Step()) {
        for (int i = aClipper.DisplayStart; i < aClipper.DisplayEnd; ++i) {
          ImGui::TableNextColumn();
          ImGui::Text("%d", i);
          for (const char *aField : {"i", "font", "text"}) {
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(aFrames[i].Get<std::string>(aField).c_str());
          }
        }
      }
      ImGui::EndTable();
    }
    ImGui::EndChild();
  }
};

template <typename Function>
void Tab(const char *theTitle, Function theDraw) {
  if (ImGui::BeginTabItem(theTitle)) {
    ImGui::PushID(theTitle);
    theDraw();
    ImGui::PopID();
    ImGui::EndTabItem();
  }
}

struct Desktop {
  bool mSDL = false;
  bool mImGui = false;
  bool mImGuiSDL = false;
  bool mImGuiGL = false;
  std::unique_ptr<Sexy::SexyAppBase> mApp;

  ~Desktop() {
    if (mImGuiGL) {
      ImGui_ImplOpenGL3_Shutdown();
    }
    if (mImGuiSDL) {
      ImGui_ImplSDL3_Shutdown();
    }
    if (mImGui) {
      ImGui::DestroyContext();
    }
    gDialog.reset();
    gWindow = nullptr;
    mApp.reset();
    if (mSDL) {
      SDL_Quit();
    }
  }
};

} // namespace

void PathInput(const char *theLabel, std::string &thePath, Picker thePicker) {
  ImGui::PushID(theLabel);
  const auto &aStyle = ImGui::GetStyle();
  const float aReserved = ImGui::CalcTextSize(theLabel).x + ImGui::CalcTextSize("...").x +
                          2 * (aStyle.ItemSpacing.x + aStyle.FramePadding.x);
  ImGui::SetNextItemWidth(std::max(55.0f, std::min(ImGui::CalcItemWidth(), ImGui::GetContentRegionAvail().x - aReserved)));
  ImGui::InputText("##path", &thePath);
  if (!thePath.empty()) {
    ImGui::SetItemTooltip("%s", thePath.c_str());
  }
  ImGui::SameLine();
  ImGui::BeginDisabled(static_cast<bool>(gDialog));
  if (ImGui::Button("...")) {
    gDialog = std::make_shared<DialogResult>();
    gDialog->mTarget = &thePath;
    auto *aContext = new std::shared_ptr<DialogResult>(gDialog);
    if (thePicker == Picker::Folder) {
      SDL_ShowOpenFolderDialog(FileSelected, aContext, gWindow, nullptr, false);
    } else if (thePicker == Picker::Save) {
      SDL_ShowSaveFileDialog(FileSelected, aContext, gWindow, nullptr, 0, nullptr);
    } else {
      SDL_ShowOpenFileDialog(FileSelected, aContext, gWindow, nullptr, 0, nullptr, false);
    }
  }
  ImGui::EndDisabled();
  ImGui::SameLine();
  ImGui::TextUnformatted(theLabel);
  ImGui::PopID();
}

void ShowStatus(const std::string &theStatus) {
  if (!theStatus.empty()) {
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(theStatus.c_str());
    ImGui::PopTextWrapPos();
  }
}

void GuiAction(std::string &theStatus, const std::function<std::string()> &theAction) {
  try {
    theStatus = theAction();
  } catch (const std::exception &anError) {
    theStatus = anError.what();
  }
}

fs::path ProjectPath(const fs::path &theRelative) {
  if (fs::exists(theRelative)) {
    return theRelative;
  }
  if (const auto *aBase = SDL_GetBasePath()) {
    auto aCandidate = fs::path(aBase).parent_path().parent_path() / theRelative;
    if (fs::exists(aCandidate)) {
      return aCandidate;
    }
    if (theRelative.begin() != theRelative.end() && *theRelative.begin() == "assets") {
      return fs::path(aBase) / theRelative.lexically_relative("assets");
    }
  }
  return theRelative;
}

int RunGui() {
  Desktop aDesktop;
  aDesktop.mSDL = SDL_Init(SDL_INIT_VIDEO);
  if (!aDesktop.mSDL) {
    throw std::runtime_error(std::format("SDL: {}", SDL_GetError()));
  }
  aDesktop.mApp = std::make_unique<Sexy::SexyAppBase>();
  auto &anApp = *aDesktop.mApp;
  anApp.mTitle = "ResoddedTools";
  anApp.mWidth = 1440;
  anApp.mHeight = 920;
  anApp.mWindow = std::make_unique<Sexy::Window>(&anApp);
  gWindow = anApp.mWindow->mInternalWindow;
  if (!gWindow) {
    throw std::runtime_error(std::format("Cannot create window: {}", SDL_GetError()));
  }
  SDL_SetWindowMinimumSize(gWindow, 800, 550);
  anApp.mRenderer = std::make_unique<Sexy::Renderer>(&anApp);
  if (!anApp.mRenderer->InitGLContext() || !anApp.mRenderer->InitBuffers()) {
    throw std::runtime_error(std::format("Cannot initialize OpenGL: {}", SDL_GetError()));
  }
  SDL_GL_SetSwapInterval(1);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  aDesktop.mImGui = true;
  auto &anIo = ImGui::GetIO();
  anIo.IniFilename = nullptr;
  anIo.ConfigFlags = static_cast<ImGuiConfigFlags>(
      static_cast<unsigned>(anIo.ConfigFlags) | static_cast<unsigned>(ImGuiConfigFlags_NavEnableKeyboard));
  ImGui::StyleColorsDark();
  auto &aStyle = ImGui::GetStyle();
  aStyle.WindowPadding = ImVec2(15, 14);
  aStyle.FramePadding = ImVec2(8, 5);
  aStyle.ItemSpacing = ImVec2(8, 8);
  aStyle.ChildRounding = aStyle.FrameRounding = 4.0f;
  aDesktop.mImGuiSDL = ImGui_ImplSDL3_InitForOpenGL(gWindow, anApp.mRenderer->mContext);
  aDesktop.mImGuiGL = ImGui_ImplOpenGL3_Init("#version 330 core");
  if (!aDesktop.mImGuiSDL || !aDesktop.mImGuiGL) {
    throw std::runtime_error("Cannot initialize Dear ImGui");
  }

  FontTab aFont;
  PakPanel aPack;
  PakPanel anExtract;
  ResourceTab aResource;
  ReanimTab aReanim;
  EffectEditors anEffects(anApp);
  bool aRunning = true;
  while (aRunning) {
    SDL_Event anEvent;
    while (SDL_PollEvent(&anEvent)) {
      ImGui_ImplSDL3_ProcessEvent(&anEvent);
      if (anEvent.type == SDL_EVENT_QUIT || anEvent.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
        aRunning = false;
      }
    }
    if (!aRunning) {
      break;
    }
    ReceiveDialog();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    const auto *aViewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(aViewport->WorkPos);
    ImGui::SetNextWindowSize(aViewport->WorkSize);
    const auto aWindowFlags = static_cast<ImGuiWindowFlags>(
        static_cast<unsigned>(ImGuiWindowFlags_NoDecoration) | static_cast<unsigned>(ImGuiWindowFlags_NoMove) |
        static_cast<unsigned>(ImGuiWindowFlags_NoResize) | static_cast<unsigned>(ImGuiWindowFlags_NoSavedSettings));
    ImGui::Begin("ResoddedTools", nullptr, aWindowFlags);
    if (ImGui::BeginTabBar("Tools")) {
      Tab("Font Builder", [&] { aFont.Draw(); });
      Tab("Pak Packer", [&] { aPack.Draw(true); anExtract.Draw(false); });
      Tab("Resource Gen", [&] { aResource.Draw(anEffects); });
      Tab("Reanim", [&] { aReanim.Draw(); });
      Tab("Particle Editor", [&] { anEffects.ParticleTab(); });
      Tab("Trail Editor", [&] { anEffects.TrailTab(); });
      ImGui::EndTabBar();
    }
    ImGui::End();
    ImGui::Render();
    int aWidth = 0;
    int aHeight = 0;
    SDL_GetWindowSizeInPixels(gWindow, &aWidth, &aHeight);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, aWidth, aHeight);
    glClearColor(0.09f, 0.10f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(gWindow);
  }
  return 0;
}

} // namespace Tools
