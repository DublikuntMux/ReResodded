#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

#include <glad/glad.h>
#include <imgui.h>
#include <imgui_stdlib.h>

#include "Common/ConstEnums.hpp"
#include "Definitions.hpp"
#include "Files.hpp"
#include "Gui.hpp"
#include "ImageLib.hpp"
#include "Resources.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "TodLib/Definition.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/Trail.hpp"

namespace Tools {
namespace {

class Assets {
public:
  std::string mRoot = ProjectPath("assets").string();

  explicit Assets(Sexy::SexyAppBase &theApp) : mApp(theApp) {}

  bool Changed() const { return mRoot != mLoadedRoot; }

  void Refresh() {
    if (!Changed()) {
      return;
    }
    mLoadedRoot = mRoot;
    mEntries.clear();
    mImages.clear();
    mStatus.clear();
    const auto aManifest = fs::path(mLoadedRoot) / "properties/resources.xml";
    if (!fs::is_regular_file(aManifest)) {
      return;
    }
    GuiAction(mStatus, [&] {
      for (auto &aGroup : ListResources(LoadManifest(aManifest))) {
        for (auto &anEntry : aGroup.mEntries) {
          if (anEntry.mType == "Image") {
            auto anId = anEntry.mId;
            mEntries.emplace(std::move(anId), std::move(anEntry));
          }
        }
      }
      return std::string{};
    });
  }

  Sexy::Image *Resolve(std::string_view theId) {
    if (theId.empty()) {
      return nullptr;
    }
    if (auto const anImage = mImages.find(theId); anImage != mImages.end()) {
      return anImage->second.get();
    }

    const auto aManifestImage = mEntries.find(theId);
    const fs::path aRoot(mLoadedRoot);
    std::vector<fs::path> aCandidates;
    if (aManifestImage != mEntries.end()) {
      aCandidates.push_back(aRoot / aManifestImage->second.mPath);
    }
    aCandidates.push_back(aRoot / theId);
    std::string_view aStem = theId;
    if (aStem.starts_with("IMAGE_REANIM_")) {
      aStem.remove_prefix(13);
    } else if (aStem.starts_with("IMAGE_")) {
      aStem.remove_prefix(6);
    }
    for (const auto *aFolder : {"particles", "images", "reanim", ""}) {
      aCandidates.push_back(aRoot / aFolder / aStem);
    }

    std::unique_ptr<Sexy::Image> anImage;
    for (const auto &aCandidate : aCandidates) {
      auto aPixels = ImageLib::GetImage(aCandidate.string());
      if (!aPixels) {
        continue;
      }
      anImage = std::make_unique<Sexy::Image>(&mApp);
      anImage->mFilePath = aCandidate.string();
      anImage->SetBits(aPixels->GetBits(), aPixels->mWidth, aPixels->mHeight);
      if (aManifestImage != mEntries.end()) {
        anImage->mNumRows = std::clamp(aManifestImage->second.mRows, 1, aPixels->mHeight);
        anImage->mNumCols = std::clamp(aManifestImage->second.mCols, 1, aPixels->mWidth);
      }
      break;
    }
    if (!anImage) {
      mStatus = std::format("Image unavailable: {}", theId);
    }
    return mImages.emplace(std::string(theId), std::move(anImage)).first->second.get();
  }

  bool ChooseImage(std::string &theId) {
    const auto &aStyle = ImGui::GetStyle();
    const float aReserved = ImGui::CalcTextSize("ImageChoose image").x + 2 * (aStyle.FramePadding.x + aStyle.ItemSpacing.x);
    ImGui::SetNextItemWidth(std::max(60.0f, ImGui::GetContentRegionAvail().x - aReserved));
    bool aChanged = ImGui::InputText("Image", &theId);
    ImGui::SameLine();
    if (ImGui::Button("Choose image")) {
      mFilter.clear();
      ImGui::OpenPopup("Images");
    }
    if (ImGui::BeginPopup("Images")) {
      ImGui::InputText("Filter", &mFilter);
      ImGui::BeginChild("Image list", ImVec2(360, 300));
      for (const auto &[anId, anEntry] : mEntries) {
        if ((mFilter.empty() || anId.contains(mFilter) || anEntry.mPath.string().contains(mFilter)) &&
            ImGui::Selectable(anId.c_str(), anId == theId)) {
          theId = anId;
          aChanged = true;
          ImGui::CloseCurrentPopup();
        }
      }
      ImGui::EndChild();
      ImGui::EndPopup();
    }
    return aChanged;
  }

  const std::string &Status() const { return mStatus; }

private:
  Sexy::SexyAppBase &mApp;
  std::string mLoadedRoot;
  std::string mStatus;
  std::string mFilter;
  std::map<std::string, ResourceEntry, std::less<>> mEntries;
  std::map<std::string, std::unique_ptr<Sexy::Image>, std::less<>> mImages;
};

class PreviewSurface {
public:
  explicit PreviewSurface(Sexy::SexyAppBase &theApp) : mApp(theApp) {}

  ImVec2 mMin;
  ImVec2 mSize;
  ImVec2 mCenter;
  ImVec4 mColor{0.09f, 0.10f, 0.13f, 1.0f};
  float mZoom = 1.0f;
  bool mChecker = false;
  bool mGrid = false;

  void Begin() {
    mMin = ImGui::GetCursorScreenPos();
    const auto aSize = ImGui::GetContentRegionAvail();
    mSize = {std::max(aSize.x, 1.0f), std::max(aSize.y, 1.0f)};
    ImGui::InvisibleButton("Preview canvas", mSize);
    const int aWidth = std::clamp(static_cast<int>(std::round(mSize.x / mZoom)), 1, 4096);
    const int aHeight = std::clamp(static_cast<int>(std::round(mSize.y / mZoom)), 1, 4096);
    if (!mTarget || mTarget->mWidth != aWidth || mTarget->mHeight != aHeight) {
      mTarget = std::make_unique<Sexy::Image>(&mApp);
      mTarget->Create(aWidth, aHeight);
      mTarget->MakeRenderTarget();
    }
    mCenter = {aWidth * 0.5f, aHeight * 0.5f};
  }

  Sexy::Graphics Graphics() {
    glBindFramebuffer(GL_FRAMEBUFFER, mTarget->mFBO);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(mColor.x, mColor.y, mColor.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    DrawBackdrop();
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    Sexy::Graphics aGraphics(mTarget.get());
    aGraphics.mTransX = mCenter.x;
    aGraphics.mTransY = mCenter.y;
    return aGraphics;
  }

  void Display() const {
    const auto aMax = ImVec2(mMin.x + mSize.x, mMin.y + mSize.y);
    auto *aDraw = ImGui::GetWindowDrawList();
    aDraw->AddImage(static_cast<ImTextureID>(mTarget->mTexID), mMin, aMax);
    aDraw->AddRect(mMin, aMax, IM_COL32(100, 112, 130, 180));
  }

  Sexy::SexyVector2 Mouse() const {
    const auto aMouse = ImGui::GetIO().MousePos;
    return {(aMouse.x - mMin.x) * mTarget->mWidth / mSize.x - mCenter.x,
            (aMouse.y - mMin.y) * mTarget->mHeight / mSize.y - mCenter.y};
  }

  ImVec2 Screen(Sexy::SexyVector2 thePoint) const {
    return {mMin.x + (thePoint.x + mCenter.x) * mSize.x / mTarget->mWidth,
            mMin.y + (thePoint.y + mCenter.y) * mSize.y / mTarget->mHeight};
  }

private:
  Sexy::SexyAppBase &mApp;
  std::unique_ptr<Sexy::Image> mTarget;

  void DrawBackdrop() const {
    if (!mGrid && !mChecker) {
      return;
    }
    const auto aFill = [&](int theX, int theY, int theWidth, int theHeight, float theLight) {
      glScissor(theX, theY, theWidth, theHeight);
      glClearColor(mColor.x + theLight, mColor.y + theLight, mColor.z + theLight, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
    };
    const int aTile = 24;
    glEnable(GL_SCISSOR_TEST);
    if (mChecker) {
      for (int y = 0; y < mTarget->mHeight; y += aTile) {
        for (int x = ((y / aTile) % 2) * aTile; x < mTarget->mWidth; x += aTile * 2) {
          aFill(x, y, aTile, aTile, 0.065f);
        }
      }
    }
    if (mGrid) {
      for (int x = static_cast<int>(mCenter.x) % aTile; x < mTarget->mWidth; x += aTile) {
        aFill(x, 0, 1, mTarget->mHeight, 0.12f);
      }
      for (int y = static_cast<int>(mCenter.y) % aTile; y < mTarget->mHeight; y += aTile) {
        aFill(0, y, mTarget->mWidth, 1, 0.12f);
      }
    }
  }
};

struct Clock {
  bool mPlaying = true;
  bool mStep = false;
  float mTimeScale = 1.0f;
  float mPending = 0.0f;

  int Ticks() {
    if (std::exchange(mStep, false)) {
      return 1;
    }
    if (!mPlaying) {
      return 0;
    }
    mPending += std::min(ImGui::GetIO().DeltaTime, 0.1f) * 100.0f * mTimeScale;
    const auto aTicks = static_cast<int>(mPending);
    mPending -= aTicks;
    return aTicks;
  }

  void Buttons() {
    if (ImGui::Button(mPlaying ? "Pause" : "Play")) {
      mPlaying = !mPlaying;
    }
    ImGui::SameLine();
    if (ImGui::Button("Step frame")) {
      mPlaying = false;
      mStep = true;
    }
  }
};

bool EditCurve(const char *theLabel, TodCurves &theCurve) {
  const auto anIndex = static_cast<size_t>(theCurve);
  const std::string aLabel(anIndex < CURVE_NAMES.size() ? CURVE_NAMES[anIndex] : "Unknown");
  bool aChanged = false;
  if (ImGui::BeginCombo(theLabel, aLabel.c_str())) {
    for (size_t i = 0; i < CURVE_NAMES.size(); ++i) {
      const std::string aCurveName(CURVE_NAMES[i]);
      if (ImGui::Selectable(aCurveName.c_str(), i == anIndex)) {
        theCurve = static_cast<TodCurves>(i);
        aChanged = true;
      }
    }
    ImGui::EndCombo();
  }
  return aChanged;
}

void Plot(const Track &theTrack) {
  if (theTrack.empty()) {
    return;
  }
  std::array<float, 65> aMin{};
  std::array<float, 65> aMax{};
  std::array<float, 65> aMid{};
  for (size_t i = 0; i < aMin.size(); ++i) {
    const float aTime = static_cast<float>(i) / (aMin.size() - 1);
    const float aFirst = Evaluate(theTrack, aTime, 0.0f);
    const float aLast = Evaluate(theTrack, aTime, 1.0f);
    const auto aMiddle = Evaluate(theTrack, aTime, 0.5f);
    if (!std::isfinite(aFirst) || !std::isfinite(aLast) || !std::isfinite(aMiddle)) {
      return;
    }
    aMin[i] = std::min({aFirst, aLast, aMiddle});
    aMax[i] = std::max({aFirst, aLast, aMiddle});
    aMid[i] = aMiddle;
  }
  const auto aMinValue = *std::ranges::min_element(aMin);
  const auto aMaxValue = *std::ranges::max_element(aMax);
  const double aRangeSize = std::max(0.0001, static_cast<double>(aMaxValue) - aMinValue);
  const auto aFrom = ImGui::GetCursorScreenPos();
  const ImVec2 aSize(ImGui::GetContentRegionAvail().x, 82);
  ImGui::Dummy(aSize);
  auto *aDraw = ImGui::GetWindowDrawList();
  aDraw->AddRectFilled(aFrom, ImVec2(aFrom.x + aSize.x, aFrom.y + aSize.y), IM_COL32(26, 30, 37, 255), 4.0f);
  std::array<ImVec2, 65> aLine;
  const auto aYAt = [&](float theValue) {
    return aFrom.y + aSize.y - 7 - static_cast<float>((static_cast<double>(theValue) - aMinValue) / aRangeSize) * (aSize.y - 14);
  };
  for (size_t i = 0; i < aMin.size(); ++i) {
    const float anX = aFrom.x + 6 + (aSize.x - 12) * i / (aMin.size() - 1);
    aLine[i] = ImVec2(anX, aYAt(aMid[i]));
    aDraw->AddLine(ImVec2(anX, aYAt(aMin[i])), ImVec2(anX, aYAt(aMax[i])), IM_COL32(93, 142, 183, 110), 2.0f);
  }
  aDraw->AddPolyline(aLine.data(), static_cast<int>(aLine.size()), IM_COL32(127, 204, 250, 255), ImDrawFlags_None, 2.0f);
  const auto aRange = std::format("{:.4g} … {:.4g}", aMinValue, aMaxValue);
  aDraw->AddText(ImVec2(aFrom.x + 8, aFrom.y + 5), IM_COL32(220, 225, 232, 225), aRange.c_str());
}

struct TrackInput {
  ImGuiID mActive{};
  std::string mText;
  std::string mError;

  bool Draw(const char *theName, Track &theTrack) {
    bool aChanged = false;
    ImGui::PushID(theName);
    if (ImGui::TreeNode("Track", "%s (%zu)", theName, theTrack.size())) {
      const ImGuiID anId = ImGui::GetID("PopCap track text");
      std::string aDisplayText = mActive == anId ? mText : TrackText(theTrack);
      if (ImGui::InputText("PopCap track text", &aDisplayText)) {
        mActive = anId;
        mText = std::move(aDisplayText);
        try {
          theTrack = ParseTrack(mText);
          mError.clear();
          aChanged = true;
        } catch (const std::exception &anError) {
          mError = anError.what();
        }
      }
      if (mActive == anId && !mError.empty()) {
        ShowStatus(mError);
      }
      if (ImGui::IsItemDeactivated() && mError.empty()) {
        mActive = 0;
      }
      Plot(theTrack);
      if (ImGui::SmallButton("Add node")) {
        const float aValue = theTrack.empty() ? 0.0f : theTrack.back().mHighValue;
        theTrack.push_back({theTrack.empty() ? 0.0f : 1.0f, aValue, aValue, TodCurves::CURVE_LINEAR, TodCurves::CURVE_LINEAR});
        aChanged = true;
        mActive = 0;
      }
      for (size_t i = 0; i < theTrack.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        auto &aNode = theTrack[i];
        bool aRemove = false;
        if (ImGui::TreeNode("Node", "Node %zu · %.4g%%", i + 1, static_cast<double>(aNode.mTime) * 100)) {
          float aPercent = aNode.mTime * 100;
          bool aNodeChanged = false;
          if (ImGui::DragFloat("Time %", &aPercent, 0.2f, 0.0f, 100.0f)) {
            aNode.mTime = aPercent / 100;
            aNodeChanged = true;
          }
          aNodeChanged |= ImGui::DragFloat("Low", &aNode.mLowValue, 0.01f);
          aNodeChanged |= ImGui::DragFloat("High", &aNode.mHighValue, 0.01f);
          aNodeChanged |= EditCurve("Curve", aNode.mCurveType);
          aNodeChanged |= EditCurve("Distribution", aNode.mDistribution);
          if (aNodeChanged) {
            aChanged = true;
            mActive = 0;
          }
          aRemove = ImGui::SmallButton("Remove node");
          ImGui::TreePop();
        }
        ImGui::PopID();
        if (aRemove) {
          theTrack.erase(theTrack.begin() + static_cast<std::ptrdiff_t>(i));
          aChanged = true;
          mActive = 0;
          break;
        }
      }
      if (aChanged && mActive == 0) {
        std::ranges::stable_sort(theTrack, [](const auto &theLeft, const auto &theRight) {
          return theLeft.mTime < theRight.mTime;
        });
      }
      ImGui::TreePop();
    }
    ImGui::PopID();
    return aChanged;
  }

  void Reset() {
    mActive = 0;
    mError.clear();
  }
};

bool EditEnum(const DefField &theField, int &theValue) {
  const auto *aSymbols = static_cast<const DefSymbol *>(theField.mExtraData);
  const char *aLabel = "Unset";
  for (const auto *aSymbol = aSymbols; aSymbol->mSymbolName; ++aSymbol) {
    if (aSymbol->mSymbolValue == theValue) {
      aLabel = aSymbol->mSymbolName;
    }
  }
  bool aChanged = false;
  if (ImGui::BeginCombo(theField.mFieldName, aLabel)) {
    for (const auto *aSymbol = aSymbols; aSymbol->mSymbolName; ++aSymbol) {
      if (ImGui::Selectable(aSymbol->mSymbolName, aSymbol->mSymbolValue == theValue)) {
        theValue = aSymbol->mSymbolValue;
        aChanged = true;
      }
    }
    ImGui::EndCombo();
  }
  return aChanged;
}

bool EditFlags(const DefField &theField, uint32_t &theValue) {
  if (!ImGui::TreeNode(theField.mFieldName)) {
    return false;
  }
  bool aChanged = false;
  for (const auto *aSymbol = static_cast<const DefSymbol *>(theField.mExtraData); aSymbol->mSymbolName; ++aSymbol) {
    const auto aMask = uint32_t{1} << static_cast<unsigned>(aSymbol->mSymbolValue);
    const char *aLabel = aSymbol->mSymbolName;
    if (std::string_view(aLabel) == "Loops") {
      aLabel = "TrailLoops";
    }
    bool anEnabled = (theValue & aMask) != 0;
    if (ImGui::Checkbox(aLabel, &anEnabled)) {
      theValue = anEnabled ? theValue | aMask : theValue & ~aMask;
      aChanged = true;
    }
  }
  ImGui::TreePop();
  return aChanged;
}

bool InspectFields(Definition &theDefinition, TrackInput &theTrackEditor, Assets &theAssets);

bool EditFields(const DefField &theField, Definitions &theFields, TrackInput &theTrackEditor, Assets &theAssets) {
  if (!ImGui::TreeNode(theField.mFieldName)) {
    return false;
  }
  bool aChanged = false;
  ImGui::BeginDisabled(theFields.size() >= MAX_PARTICLE_FIELDS);
  if (ImGui::SmallButton("Add field")) {
    auto &aField = theFields.emplace_back(*static_cast<const DefMap *>(theField.mExtraData));
    aField.Get<int>("FieldType") = static_cast<int>(ParticleFieldType::FIELD_ACCELERATION);
    aChanged = true;
  }
  ImGui::EndDisabled();
  int aRemove = -1;
  for (size_t i = 0; i < theFields.size(); ++i) {
    ImGui::PushID(static_cast<int>(i));
    if (ImGui::TreeNode("Field", "Field %zu", i + 1)) {
      aChanged |= InspectFields(theFields[i], theTrackEditor, theAssets);
      if (ImGui::SmallButton("Remove field")) {
        aRemove = static_cast<int>(i);
      }
      ImGui::TreePop();
    }
    ImGui::PopID();
  }
  if (aRemove >= 0) {
    theFields.erase(theFields.begin() + aRemove);
    theTrackEditor.Reset();
    aChanged = true;
  }
  ImGui::TreePop();
  return aChanged;
}

bool InspectFields(Definition &theDefinition, TrackInput &theTrackEditor, Assets &theAssets) {
  bool aChanged = false;
  for (size_t i = 0; i < theDefinition.mFields.size(); ++i) {
    const auto &aField = theDefinition.mMap->mMapFields[i];
    auto &aValue = theDefinition.mFields[i];
    switch (aField.mFieldType) {
    case DefFieldType::DT_INT:
      aChanged |= ImGui::InputInt(aField.mFieldName, &std::get<int>(aValue));
      break;
    case DefFieldType::DT_FLOAT:
      aChanged |= ImGui::InputFloat(aField.mFieldName, &std::get<float>(aValue));
      break;
    case DefFieldType::DT_STRING:
      aChanged |= ImGui::InputText(aField.mFieldName, &std::get<std::string>(aValue));
      break;
    case DefFieldType::DT_ENUM:
      aChanged |= EditEnum(aField, std::get<int>(aValue));
      break;
    case DefFieldType::DT_FLAGS:
      aChanged |= EditFlags(aField, std::get<uint32_t>(aValue));
      break;
    case DefFieldType::DT_IMAGE:
      aChanged |= theAssets.ChooseImage(std::get<std::string>(aValue));
      break;
    case DefFieldType::DT_TRACK_FLOAT:
      aChanged |= theTrackEditor.Draw(aField.mFieldName, std::get<Track>(aValue));
      break;
    case DefFieldType::DT_ARRAY:
      aChanged |= EditFields(aField, std::get<Definitions>(aValue), theTrackEditor, theAssets);
      break;
    default:
      break;
    }
  }
  return aChanged;
}

struct EffectFile {
  Definition mDefinition;
  std::string mInput;
  std::string mXml;
  std::string mCompiled;
  std::string mStatus;
  TrackInput mTracks;

  explicit EffectFile(const DefMap &theMap) : mDefinition(theMap) {}

  bool Open() {
    bool aLoaded = false;
    GuiAction(mStatus, [&] {
      mDefinition = LoadDefinition(mInput, *mDefinition.mMap);
      auto aPath = fs::path(mInput);
      if (aPath.extension() == ".compiled") {
        aPath.replace_extension();
      }
      mXml = aPath.string();
      mCompiled = mXml + ".compiled";
      mTracks.Reset();
      aLoaded = true;
      return std::format("Opened {}", mInput);
    });
    return aLoaded;
  }

  bool Controls() {
    bool aChanged = false;
    PathInput("Input", mInput);
    if (ImGui::Button("Open")) {
      aChanged = Open();
    }
    ImGui::SameLine();
    if (ImGui::Button("New")) {
      mDefinition = Definition(*mDefinition.mMap);
      mTracks.Reset();
      mStatus.clear();
      aChanged = true;
    }
    PathInput("XML output", mXml, Picker::Save);
    if (ImGui::Button("Save XML")) {
      GuiAction(mStatus, [&] {
        SaveDefinition(mXml, mDefinition, false);
        return std::format("Wrote {}", mXml);
      });
    }
    PathInput("Compiled output", mCompiled, Picker::Save);
    if (ImGui::Button("Compile")) {
      GuiAction(mStatus, [&] {
        SaveDefinition(mCompiled, mDefinition, true);
        return std::format("Wrote {}", mCompiled);
      });
    }
    ShowStatus(mStatus);
    return aChanged;
  }
};

void SetParticleDefaults(TodEmitterDefinition &theEmitter) {
  // TodParticleLoadADef applies these defaults after loading a cache.
  for (auto *aTrack : {&theEmitter.mSpawnMinActive, &theEmitter.mSpawnMaxActive, &theEmitter.mSpawnMaxLaunched}) {
    FloatTrackSetDefault(*aTrack, -1.0f);
  }
  FloatTrackSetDefault(theEmitter.mParticleDuration, 100.0f);
  for (auto *aTrack : {
           &theEmitter.mSystemRed,
           &theEmitter.mSystemGreen,
           &theEmitter.mSystemBlue,
           &theEmitter.mSystemAlpha,
           &theEmitter.mSystemBrightness,
           &theEmitter.mParticleRed,
           &theEmitter.mParticleGreen,
           &theEmitter.mParticleBlue,
           &theEmitter.mParticleAlpha,
           &theEmitter.mParticleBrightness,
           &theEmitter.mParticleScale,
           &theEmitter.mParticleStretch,
       }) {
    FloatTrackSetDefault(*aTrack, 1.0f);
  }
}

void ValidatePreview(const Definition &theDefinition) {
  for (const auto &aValue : theDefinition.mFields) {
    if (const auto *aTrack = std::get_if<Track>(&aValue)) {
      for (const auto &aNode : *aTrack) {
        if (!std::isfinite(aNode.mTime) || !std::isfinite(aNode.mLowValue) || !std::isfinite(aNode.mHighValue) ||
            std::abs(aNode.mLowValue) > 1000000.0f || std::abs(aNode.mHighValue) > 1000000.0f) {
          throw std::runtime_error("Track values are outside the live preview range");
        }
      }
    } else if (const auto *anArray = std::get_if<Definitions>(&aValue)) {
      for (const auto &aChild : *anArray) {
        ValidatePreview(aChild);
      }
    }
  }
}

struct EmitterVisibility {
  bool mMuted = false;
};

class ParticleSimulation {
public:
  ParticleSimulation() { mHolder.InitializeHolder(); }
  ~ParticleSimulation() { Clear(); }
  ParticleSimulation(const ParticleSimulation &) = delete;
  ParticleSimulation &operator=(const ParticleSimulation &) = delete;

  Sexy::SexyVector2 mOrigin;
  int mAge = 0;

  void Clear() {
    if (mSystem) {
      mHolder.mParticleSystems.DataArrayFree(mSystem);
      mSystem = nullptr;
    }
    DefinitionFreeMap(&PARTICLE_DEF_MAP, &mRuntime);
  }

  void Reset(const Definition &theDefinition, Assets &theAssets, int theReplay) {
    Clear();
    ValidatePreview(theDefinition);
    const auto &anEmitters = theDefinition.Get<Definitions>("Emitter");
    if (anEmitters.size() > MAX_EMITTER_SIZE ||
        std::ranges::any_of(anEmitters, [](const Definition &theEmitter) {
          return theEmitter.Get<Definitions>("Field").size() > MAX_PARTICLE_FIELDS ||
                 theEmitter.Get<Definitions>("SystemField").size() > MAX_PARTICLE_FIELDS;
        })) {
      throw std::runtime_error("Too many emitters or fields for the runtime preview");
    }
    PopulateRuntimeDefinition(theDefinition, &mRuntime, [&](std::string_view theId) { return theAssets.Resolve(theId); });
    for (int i = 0; i < mRuntime.mEmitterDefCount; ++i) {
      auto &anEmitter = mRuntime.mEmitterDefs[i];
      anEmitter.mImageFrames = std::clamp(anEmitter.mImageFrames, 1, 4096);
      anEmitter.mImageCol = std::clamp(anEmitter.mImageCol, 0, 4096);
      anEmitter.mImageRow = std::clamp(anEmitter.mImageRow, 0, 4096);
      for (const auto *aTrack : {&anEmitter.mSpawnMinActive, &anEmitter.mSpawnMaxActive}) {
        for (int j = 0; j < aTrack->mCountNodes; ++j) {
          auto &aNode = aTrack->mNodes[j];
          aNode.mLowValue = std::min(aNode.mLowValue, static_cast<float>(MAX_PARTICLE_INSTANCE_SIZE));
          aNode.mHighValue = std::min(aNode.mHighValue, static_cast<float>(MAX_PARTICLE_INSTANCE_SIZE));
        }
      }
      SetParticleDefaults(anEmitter);
    }
    mSystem = mHolder.AllocParticleSystemFromDef(mOrigin.x, mOrigin.y, 0, &mRuntime, ParticleEffect::PARTICLE_NONE);
    mAge = 0;
    Update(std::min(theReplay, 300));
  }

  void Update(int theTicks) {
    for (int i = 0; i < theTicks && mSystem && !mSystem->mDead; ++i) {
      mSystem->Update();
      ++mAge;
    }
  }

  void Move(Sexy::SexyVector2 thePoint) {
    mOrigin = thePoint;
    if (mSystem) {
      mSystem->SystemMove(thePoint.x, thePoint.y);
    }
  }

  bool IsDead() const { return (mSystem == nullptr) || mSystem->mDead; }
  unsigned Count() const { return mHolder.mParticles.mSize; }

  void Draw(Sexy::Graphics &theGraphics, const std::vector<EmitterVisibility> &theVisibility, int theSolo) {
    if (!mSystem) {
      return;
    }
    for (const auto anId : mSystem->mEmitterList) {
      auto *anEmitter = mHolder.mEmitters.DataArrayGet(anId);
      const auto anIndex = anEmitter->mEmitterDef - mRuntime.mEmitterDefs;
      const bool aVisible = theSolo >= 0 ? anIndex == theSolo : !theVisibility[anIndex].mMuted;
      if (aVisible) {
        anEmitter->Draw(&theGraphics);
      }
    }
  }

private:
  TodParticleDefinition mRuntime{};
  TodParticleHolder mHolder;
  TodParticleSystem *mSystem{};
};

struct ParticleEditor {
  EffectFile mFile{PARTICLE_DEF_MAP};
  Assets mAssets;
  PreviewSurface mSurface;
  ParticleSimulation mSimulation;
  Clock mClock;
  std::vector<EmitterVisibility> mVisibility;
  std::vector<fs::path> mExamples;
  std::string mError;
  int mSelected = -1;
  int mSolo = -1;
  bool mDirty = true;
  bool mRestart = true;
  bool mCrosshair = true;

  explicit ParticleEditor(Sexy::SexyAppBase &theApp) : mAssets(theApp), mSurface(theApp) {
    const auto aFolder = ProjectPath("raw/particles");
    if (fs::is_directory(aFolder)) {
      for (const auto &anEntry : fs::directory_iterator(aFolder)) {
        if (anEntry.is_regular_file() && anEntry.path().extension() == ".xml") {
          mExamples.push_back(anEntry.path());
        }
      }
      std::ranges::sort(mExamples);
    }
  }

  Definitions &Emitters() { return mFile.mDefinition.Get<Definitions>("Emitter"); }

  void ResetSelection() {
    mSelected = Emitters().empty() ? -1 : 0;
    mVisibility.assign(Emitters().size(), {});
    mSolo = -1;
    mDirty = mRestart = true;
  }

  void Files() {
    if (mFile.Controls()) {
      ResetSelection();
    }
    if (!mExamples.empty() && ImGui::BeginCombo("Quick open", "")) {
      for (const auto &aPath : mExamples) {
        if (ImGui::Selectable(aPath.filename().string().c_str())) {
          mFile.mInput = aPath.string();
          if (mFile.Open()) {
            ResetSelection();
          }
        }
      }
      ImGui::EndCombo();
    }
    PathInput("Assets", mAssets.mRoot, Picker::Folder);
    mDirty |= mAssets.Changed();
  }

  void EmitterList() {
    if (ImGui::SmallButton("Add emitter")) {
      auto &anEmitter = Emitters().emplace_back(EMITTER_DEF_MAP);
      anEmitter.Get<std::string>("Name") = std::format("Emitter {}", Emitters().size());
      anEmitter.Get<Track>("SpawnRate") = ParseTrack("12");
      anEmitter.Get<Track>("ParticleDuration") = ParseTrack("100");
      anEmitter.Get<Track>("LaunchSpeed") = ParseTrack("80");
      anEmitter.Get<Track>("LaunchAngle") = ParseTrack("[0 360]");
      anEmitter.Get<uint32_t>("ParticleFlags") = uint32_t{1} << static_cast<unsigned>(ParticleFlags::PARTICLE_SYSTEM_LOOPS);
      anEmitter.Get<std::string>("Image") = "IMAGE_WHITEPIXEL";
      mSelected = static_cast<int>(Emitters().size()) - 1;
      mVisibility.emplace_back();
      mFile.mTracks.Reset();
      mDirty = true;
    }
    ImGui::BeginDisabled(mSelected < 0);
    ImGui::SameLine();
    if (ImGui::SmallButton("Duplicate")) {
      auto aCopy = Emitters()[mSelected];
      aCopy.Get<std::string>("Name") += " copy";
      Emitters().push_back(std::move(aCopy));
      mVisibility.emplace_back();
      mSelected = static_cast<int>(Emitters().size()) - 1;
      mFile.mTracks.Reset();
      mDirty = true;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Remove")) {
      Emitters().erase(Emitters().begin() + mSelected);
      mVisibility.erase(mVisibility.begin() + mSelected);
      if (mSolo == mSelected) {
        mSolo = -1;
      } else if (mSolo > mSelected) {
        --mSolo;
      }
      mSelected = std::min(mSelected, static_cast<int>(Emitters().size()) - 1);
      mFile.mTracks.Reset();
      mDirty = true;
    }
    ImGui::EndDisabled();

    ImGui::SeparatorText("Emitters");
    for (size_t i = 0; i < Emitters().size(); ++i) {
      ImGui::PushID(static_cast<int>(i));
      const auto &aName = Emitters()[i].Get<std::string>("Name");
      if (ImGui::Selectable(aName.empty() ? "Unnamed emitter" : aName.c_str(), mSelected == static_cast<int>(i))) {
        mSelected = static_cast<int>(i);
        mFile.mTracks.Reset();
      }
      ImGui::Checkbox("Mute", &mVisibility[i].mMuted);
      ImGui::SameLine();
      bool aSolo = mSolo == static_cast<int>(i);
      if (ImGui::Checkbox("Solo", &aSolo)) {
        mSolo = aSolo ? static_cast<int>(i) : -1;
      }
      ImGui::PopID();
    }
  }

  void Preview() {
    mClock.Buttons();
    ImGui::SameLine();
    if (ImGui::Button("Restart")) {
      mRestart = true;
    }
    ImGui::SameLine();
    ImGui::Text("%u active", mSimulation.Count());
    ImGui::SliderFloat("Time scale", &mClock.mTimeScale, 0.10f, 3.0f, "%.2fx");
    ImGui::SliderFloat("Zoom", &mSurface.mZoom, 0.25f, 4.0f, "%.2fx");
    ImGui::ColorEdit3("Background", &mSurface.mColor.x, ImGuiColorEditFlags_NoInputs);
    ImGui::SameLine();
    ImGui::Checkbox("Checkerboard", &mSurface.mChecker);
    ImGui::Checkbox("Grid", &mSurface.mGrid);
    ImGui::SameLine();
    ImGui::Checkbox("Emitter crosshair", &mCrosshair);
    ShowStatus(mError);
    ShowStatus(mAssets.Status());

    mSurface.Begin();
    if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      mSimulation.Move(mSurface.Mouse());
      if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || mSimulation.IsDead()) {
        mRestart = true;
      }
    }
    if (mDirty || mRestart) {
      const int aReplay = mRestart ? 0 : mSimulation.mAge;
      GuiAction(mError, [&] {
        mSimulation.Clear();
        mAssets.Refresh();
        mSimulation.Reset(mFile.mDefinition, mAssets, aReplay);
        return std::string{};
      });
      mDirty = mRestart = false;
    }
    mSimulation.Update(mClock.Ticks());
    auto aGraphics = mSurface.Graphics();
    mSimulation.Draw(aGraphics, mVisibility, mSolo);
    mSurface.Display();
    if (mCrosshair) {
      const auto aPoint = mSurface.Screen(mSimulation.mOrigin);
      auto *aDraw = ImGui::GetWindowDrawList();
      aDraw->PushClipRect(mSurface.mMin, ImVec2(mSurface.mMin.x + mSurface.mSize.x, mSurface.mMin.y + mSurface.mSize.y), true);
      aDraw->AddLine(ImVec2(aPoint.x - 8, aPoint.y), ImVec2(aPoint.x + 8, aPoint.y), IM_COL32(255, 206, 132, 220));
      aDraw->AddLine(ImVec2(aPoint.x, aPoint.y - 8), ImVec2(aPoint.x, aPoint.y + 8), IM_COL32(255, 206, 132, 220));
      aDraw->PopClipRect();
    }
  }

  void Draw() {
    if (ImGui::BeginTable("Particle workspace", 3, ImGuiTableFlags_Resizable)) {
      ImGui::TableSetupColumn("Files and emitters", ImGuiTableColumnFlags_WidthStretch, 0.85f);
      ImGui::TableSetupColumn("Preview", ImGuiTableColumnFlags_WidthStretch, 1.6f);
      ImGui::TableSetupColumn("Emitter properties", ImGuiTableColumnFlags_WidthStretch, 1.1f);
      ImGui::TableNextColumn();
      ImGui::BeginChild("Emitter files");
      Files();
      EmitterList();
      ImGui::EndChild();
      // Draw the inspector first so the preview uses changes in the same frame.
      ImGui::TableSetColumnIndex(2);
      ImGui::BeginChild("Emitter inspector");
      if (mSelected >= 0) {
        mDirty |= InspectFields(Emitters()[mSelected], mFile.mTracks, mAssets);
      }
      ImGui::EndChild();
      ImGui::TableSetColumnIndex(1);
      ImGui::BeginChild("Particle preview");
      Preview();
      ImGui::EndChild();
      ImGui::EndTable();
    }
  }
};

struct TrailEditor {
  EffectFile mFile{TRAIL_DEF_MAP};
  Assets mAssets;
  PreviewSurface mSurface;
  Clock mClock;
  TrailDefinition mRuntime;
  Trail mTrail;
  std::string mError;
  ImVec4 mTint{1.0f, 1.0f, 1.0f, 1.0f};
  float mSpeed = 0.8f;
  float mRadius = 105.0f;
  float mTime = 0.0f;
  float mDurationRoll = 0.5f;
  int mMotion = 1;
  bool mDirty = true;
  bool mWireframe = false;
  bool mPoints = false;

  explicit TrailEditor(Sexy::SexyAppBase &theApp) : mAssets(theApp), mSurface(theApp) {
    const auto anExample = ProjectPath("assets/particles/IceTrail.trail");
    if (fs::is_regular_file(anExample)) {
      mFile.mInput = anExample.string();
      mFile.Open();
    }
    mTrail.mDefinition = &mRuntime;
  }

  ~TrailEditor() {
    DefinitionFreeMap(&TRAIL_DEF_MAP, &mRuntime);
  }

  void Clear() {
    mTrail.mNumTrailPoints = 0;
    mTrail.mTrailAge = 0;
    mTrail.mDead = false;
    mTime = 0.0f;
    mDurationRoll = RandRangeFloat(0.0f, 1.0f);
    UpdateDuration();
  }

  void UpdateDuration() {
    mTrail.mTrailDuration = std::max(1, static_cast<int>(FloatTrackEvaluate(mRuntime.mTrailDuration, 0.0f, mDurationRoll)));
  }

  void ApplyDefinition() {
    GuiAction(mError, [&] {
      DefinitionFreeMap(&TRAIL_DEF_MAP, &mRuntime);
      mRuntime.mImage = nullptr;
      mAssets.Refresh();
      ValidatePreview(mFile.mDefinition);
      PopulateRuntimeDefinition(mFile.mDefinition, &mRuntime, [&](std::string_view theId) { return mAssets.Resolve(theId); });
      FloatTrackSetDefault(mRuntime.mTrailDuration, 100.0f);
      for (auto *aTrack : {&mRuntime.mWidthOverLength, &mRuntime.mWidthOverTime, &mRuntime.mAlphaOverLength, &mRuntime.mAlphaOverTime}) {
        FloatTrackSetDefault(*aTrack, 1.0f);
      }
      mTrail.mNumTrailPoints = std::min(mTrail.mNumTrailPoints, std::clamp(mRuntime.mMaxPoints, 2, 20));
      UpdateDuration();
      return std::string{};
    });
    mDirty = false;
  }

  Sexy::SexyVector2 Position() const {
    const auto aPhase = mTime * mSpeed * 2 * std::numbers::pi_v<float>;
    switch (mMotion) {
    case 2:
      return {mRadius * std::sin(aPhase), mRadius * 0.62f * std::sin(aPhase * 2)};
    case 3: {
      const auto aWave = std::asin(std::sin(aPhase)) / (std::numbers::pi_v<float> * 0.5f);
      return {mRadius * aWave, 0};
    }
    default:
      return {mRadius * std::cos(aPhase), mRadius * std::sin(aPhase)};
    }
  }

  void DrawPoints() const {
    if (!mPoints) {
      return;
    }
    auto *aDraw = ImGui::GetWindowDrawList();
    aDraw->PushClipRect(mSurface.mMin, ImVec2(mSurface.mMin.x + mSurface.mSize.x, mSurface.mMin.y + mSurface.mSize.y), true);
    for (int i = 0; i < mTrail.mNumTrailPoints; ++i) {
      aDraw->AddCircleFilled(mSurface.Screen(mTrail.mTrailPoints[i].mPos), 3, IM_COL32(255, 206, 132, 255));
    }
    aDraw->PopClipRect();
  }

  void Preview() {
    mClock.Buttons();
    ImGui::SameLine();
    if (ImGui::Button("Clear")) {
      Clear();
    }
    ImGui::SameLine();
    ImGui::Text("%d points", mTrail.mNumTrailPoints);
    if (ImGui::Combo("Motion", &mMotion, "Mouse Drag\0Circular Orbit\0Figure-8\0Linear Sweep\0")) {
      Clear();
    }
    ImGui::SliderFloat("Speed", &mSpeed, 0.05f, 2.0f, "%.2f Hz");
    ImGui::SliderFloat("Radius", &mRadius, 10.0f, 275.0f, "%.0f px");
    ImGui::Checkbox("Wireframe", &mWireframe);
    ImGui::SameLine();
    ImGui::Checkbox("Points", &mPoints);
    ImGui::ColorEdit3("Background", &mSurface.mColor.x, ImGuiColorEditFlags_NoInputs);
    ShowStatus(mError);
    ShowStatus(mAssets.Status());

    if (mDirty) {
      ApplyDefinition();
    }
    mSurface.Begin();
    const bool aDrawing = mMotion == 0 && ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left);
    if (aDrawing && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || mTrail.mDead)) {
      Clear();
    }
    const int aTicks = mClock.Ticks();
    for (int i = 0; i < aTicks; ++i) {
      if (mTrail.mDead && mMotion != 0) {
        const auto aMotionTime = mTime;
        Clear();
        mTime = aMotionTime;
      }
      if (mMotion != 0 || aDrawing) {
        const auto aPoint = aDrawing ? mSurface.Mouse() : Position();
        mTrail.AddPoint(aPoint.x, aPoint.y);
      }
      if (!mTrail.mDead && (mMotion != 0 || mTrail.mNumTrailPoints != 0)) {
        mTrail.Update();
      }
      mTime += 0.01f;
    }

    mTrail.mColorOverride = Sexy::Color(static_cast<int>(mTint.x * 255), static_cast<int>(mTint.y * 255),
                                        static_cast<int>(mTint.z * 255), static_cast<int>(mTint.w * 255));
    auto aGraphics = mSurface.Graphics();
    if (mRuntime.mImage) {
      if (mWireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
      }
      mTrail.Draw(&aGraphics);
      if (mWireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
      }
    }
    mSurface.Display();
    DrawPoints();
  }

  void Draw() {
    if (ImGui::BeginTable("Trail workspace", 2, ImGuiTableFlags_Resizable)) {
      ImGui::TableSetupColumn("Trail properties", ImGuiTableColumnFlags_WidthStretch, 0.95f);
      ImGui::TableSetupColumn("Preview", ImGuiTableColumnFlags_WidthStretch, 1.65f);
      ImGui::TableNextColumn();
      ImGui::BeginChild("Trail settings");
      if (mFile.Controls()) {
        mDirty = true;
        Clear();
      }
      PathInput("Assets", mAssets.mRoot, Picker::Folder);
      mDirty |= mAssets.Changed();
      ImGui::SeparatorText("Trail properties");
      ImGui::ColorEdit4("Color override", &mTint.x);
      mDirty |= InspectFields(mFile.mDefinition, mFile.mTracks, mAssets);
      ImGui::EndChild();
      ImGui::TableNextColumn();
      ImGui::BeginChild("Trail preview");
      Preview();
      ImGui::EndChild();
      ImGui::EndTable();
    }
  }
};

struct ResourceInlinePreview {
  Sexy::SexyAppBase &mApp;
  Assets mAssets;
  PreviewSurface mSurface;
  ParticleSimulation mSimulation;
  Clock mClock;
  ResourcePreviewSpec mSpec;
  std::unique_ptr<Sexy::Image> mImage;
  std::string mResolvedPath;
  std::string mError;
  Definition mParticleDef{PARTICLE_DEF_MAP};
  Definition mReanimDef{REANIMATOR_DEF_MAP};
  std::vector<EmitterVisibility> mVisibility;
  std::vector<fs::path> mLinkedParticles;
  std::vector<fs::path> mLinkedReanims;
  std::map<std::string, std::vector<fs::path>, std::less<>> mParticleIndex;
  std::map<std::string, std::vector<fs::path>, std::less<>> mReanimIndex;
  fs::path mIndexedRoot;
  int mViewMode = 0; // 0 = Image, 1 = Particle, 2 = Reanim (stub)
  int mSelectedLinkedParticle = 0;
  int mSelectedLinkedReanim = 0;
  float mImageZoom = 1.0f;
  bool mFitImage = true;
  bool mShowSpriteGrid = true;
  bool mParticleDirty = false;
  bool mParticleRestart = false;

  explicit ResourceInlinePreview(Sexy::SexyAppBase &theApp) : mApp(theApp), mAssets(theApp), mSurface(theApp) {
    mSurface.mChecker = true;
  }

  static fs::path ResolveEffectFile(const fs::path &theAssetRoot, const fs::path &thePath, std::string_view theSubdir, std::string_view theExt) {
    if (thePath.empty()) {
      return {};
    }
    const auto aRawRoot = ProjectPath("raw");
    const std::array<fs::path, 8> aCandidates{
        thePath,
        theAssetRoot / thePath,
        theAssetRoot / "compiled" / (thePath.string() + ".compiled"),
        aRawRoot / thePath,
        theAssetRoot / theSubdir / thePath,
        theAssetRoot / "compiled" / theSubdir / (thePath.string() + ".compiled"),
        aRawRoot / theSubdir / thePath,
        aRawRoot / theSubdir / (thePath.string() + std::string(theExt)),
    };
    for (const auto &aCandidate : aCandidates) {
      if (fs::is_regular_file(aCandidate)) {
        return aCandidate;
      }
      if (!aCandidate.has_extension()) {
        fs::path aWithExt(aCandidate.string() + std::string(theExt));
        if (fs::is_regular_file(aWithExt)) {
          return aWithExt;
        }
        fs::path aWithCompiled(aWithExt.string() + ".compiled");
        if (fs::is_regular_file(aWithCompiled)) {
          return aWithCompiled;
        }
      }
    }
    return {};
  }

  void EnsureLinkIndex(const fs::path &theAssetRoot) {
    if (mIndexedRoot == theAssetRoot) {
      return;
    }
    mIndexedRoot = theAssetRoot;
    mParticleIndex.clear();
    mReanimIndex.clear();

    const auto aScanRefs = [](const fs::path &theDir, std::string_view theExt, std::string_view theOpenTag, std::string_view theCloseTag,
                              std::map<std::string, std::vector<fs::path>, std::less<>> &theIndex) {
      if (!fs::is_directory(theDir)) {
        return;
      }
      for (const auto &anEntry : fs::directory_iterator(theDir)) {
        if (!anEntry.is_regular_file() || anEntry.path().extension() != theExt) {
          continue;
        }
        try {
          const auto aContent = ReadFile(anEntry.path());
          size_t aPos = 0;
          while ((aPos = aContent.find(theOpenTag, aPos)) != std::string::npos) {
            aPos += theOpenTag.size();
            const auto anEnd = aContent.find(theCloseTag, aPos);
            if (anEnd == std::string::npos) {
              break;
            }
            const auto aRef = aContent.substr(aPos, anEnd - aPos);
            aPos = anEnd + theCloseTag.size();
            if (!aRef.empty()) {
              auto &aList = theIndex[aRef];
              if (std::ranges::find(aList, anEntry.path()) == aList.end()) {
                aList.push_back(anEntry.path());
              }
            }
          }
        } catch (...) {
          continue;
        }
      }
      for (auto &[anId, aFiles] : theIndex) {
        std::ranges::sort(aFiles);
      }
    };

    const auto aRawRoot = ProjectPath("raw");
    aScanRefs(aRawRoot / "particles", ".xml", "<Image>", "</Image>", mParticleIndex);
    aScanRefs(aRawRoot / "reanim", ".reanim", "<i>", "</i>", mReanimIndex);
  }

  static std::string ToLowerAscii(std::string_view theText) {
    std::string aResult;
    aResult.reserve(theText.size());
    for (const unsigned char aCh : theText) {
      aResult.push_back(static_cast<char>(std::tolower(aCh)));
    }
    return aResult;
  }

  static fs::path FindCaseInsensitiveFile(const fs::path &theDir, std::string_view theFileName) {
    std::error_code anEc;
    if (!fs::is_directory(theDir, anEc)) {
      return {};
    }
    auto aDirect = theDir / theFileName;
    if (fs::is_regular_file(aDirect, anEc)) {
      return aDirect;
    }
    const auto aTarget = ToLowerAscii(theFileName);
    for (const auto &anEntry : fs::directory_iterator(theDir, anEc)) {
      if (anEntry.is_regular_file(anEc) && ToLowerAscii(anEntry.path().filename().string()) == aTarget) {
        return anEntry.path();
      }
    }
    return {};
  }

  static fs::path ResolveCaseInsensitivePath(const fs::path &theRoot, const fs::path &theRelative) {
    std::error_code anEc;
    if (theRelative.is_absolute()) {
      if (fs::is_regular_file(theRelative, anEc)) {
        return theRelative;
      }
      return FindCaseInsensitiveFile(theRelative.parent_path(), theRelative.filename().string());
    }
    fs::path aCur = theRoot;
    const auto aParent = theRelative.parent_path();
    for (const auto &aPart : aParent) {
      if (aPart.empty() || aPart == ".") {
        continue;
      }
      const auto aDirect = aCur / aPart;
      if (fs::is_directory(aDirect, anEc)) {
        aCur = aDirect;
        continue;
      }
      const auto aTarget = ToLowerAscii(aPart.string());
      bool aMatched = false;
      for (const auto &anEntry : fs::directory_iterator(aCur, anEc)) {
        if (anEntry.is_directory(anEc) && ToLowerAscii(anEntry.path().filename().string()) == aTarget) {
          aCur = anEntry.path();
          aMatched = true;
          break;
        }
      }
      if (!aMatched) {
        return {};
      }
    }
    return FindCaseInsensitiveFile(aCur, theRelative.filename().string());
  }

  static fs::path ResolveImageFile(const fs::path &theAssetRoot, const fs::path &thePath) {
    if (thePath.empty()) {
      return {};
    }
    constexpr std::array<std::string_view, 6> EXTENSIONS{".png", ".jpg", ".jpeg", ".gif", ".tga", ".bmp"};
    if (auto aFound = ResolveCaseInsensitivePath(theAssetRoot, thePath); !aFound.empty()) {
      return aFound;
    }
    const auto aBaseStr = thePath.string();
    for (const auto anExt : EXTENSIONS) {
      if (auto aFound = ResolveCaseInsensitivePath(theAssetRoot, fs::path(aBaseStr + std::string(anExt))); !aFound.empty()) {
        return aFound;
      }
    }
    const auto aParent = thePath.parent_path();
    const auto aName = thePath.filename().string();
    const std::array<fs::path, 2> anAlphaBases{
        aParent.empty() ? fs::path("_" + aName) : aParent / ("_" + aName),
        fs::path(aBaseStr + "_"),
    };
    for (const auto &aBase : anAlphaBases) {
      for (const auto anExt : EXTENSIONS) {
        if (auto aFound = ResolveCaseInsensitivePath(theAssetRoot, fs::path(aBase.string() + std::string(anExt))); !aFound.empty()) {
          return aFound;
        }
      }
    }
    return {};
  }

  void LoadImagePreview(const ResourcePreviewSpec &theSpec) {
    mImage.reset();
    mResolvedPath.clear();
    mError.clear();
    if (theSpec.mPath.empty()) {
      return;
    }
    const fs::path aFullPath = theSpec.mPath.is_absolute() ? theSpec.mPath : theSpec.mAssetRoot / theSpec.mPath;
    const fs::path aResolved = ResolveImageFile(theSpec.mAssetRoot, theSpec.mPath);
    auto aPixels = ImageLib::GetImage(aFullPath.string());
    if (!aPixels && !aResolved.empty()) {
      aPixels = ImageLib::GetImage(aResolved.string());
    }
    if (!aPixels) {
      mError = std::format("Image not found: {}", aFullPath.string());
      return;
    }
    if (!theSpec.mAlphaImagePath.empty()) {
      const fs::path anAlphaFull = theSpec.mAlphaImagePath.is_absolute()
                                       ? theSpec.mAlphaImagePath
                                       : theSpec.mAssetRoot / theSpec.mAlphaImagePath;
      const fs::path anAlphaResolved = ResolveImageFile(theSpec.mAssetRoot, theSpec.mAlphaImagePath);
      auto anAlpha = ImageLib::GetImage(anAlphaFull.string(), false);
      if (!anAlpha && !anAlphaResolved.empty()) {
        anAlpha = ImageLib::GetImage(anAlphaResolved.string(), false);
      }
      if (anAlpha && anAlpha->mWidth == aPixels->mWidth && anAlpha->mHeight == aPixels->mHeight) {
        auto *aDst = aPixels->GetBits();
        const auto *aSrc = anAlpha->GetBits();
        const size_t aCount = static_cast<size_t>(aPixels->mWidth) * static_cast<size_t>(aPixels->mHeight);
        for (size_t i = 0; i < aCount; ++i) {
          const uint32_t aMask = aSrc[i] & 0xFFu;
          aDst[i] = (aDst[i] & 0x00FFFFFFu) | (aMask << 24u);
        }
      }
    }
    mImage = std::make_unique<Sexy::Image>(&mApp);
    mImage->mFilePath = aResolved.empty() ? aFullPath.string() : aResolved.string();
    mImage->SetBits(aPixels->GetBits(), aPixels->mWidth, aPixels->mHeight);
    mImage->mNumCols = std::clamp(theSpec.mCols, 1, aPixels->mWidth);
    mImage->mNumRows = std::clamp(theSpec.mRows, 1, aPixels->mHeight);
    mResolvedPath = mImage->mFilePath;
  }

  void LoadParticleFile(const fs::path &theFile) {
    mSimulation.Clear();
    mError.clear();
    mResolvedPath.clear();
    if (theFile.empty()) {
      mError = "Particle file not found.";
      return;
    }
    GuiAction(mError, [&] {
      mParticleDef = LoadDefinition(theFile, PARTICLE_DEF_MAP);
      mVisibility.assign(mParticleDef.Get<Definitions>("Emitter").size(), {});
      mResolvedPath = theFile.string();
      mParticleDirty = true;
      mParticleRestart = true;
      return std::string{};
    });
  }

  void LoadReanimMetadataStub(const fs::path &theFile) {
    mReanimDef = Definition(REANIMATOR_DEF_MAP);
    mError.clear();
    mResolvedPath.clear();
    if (theFile.empty()) {
      return;
    }
    GuiAction(mError, [&] {
      mReanimDef = LoadDefinition(theFile, REANIMATOR_DEF_MAP);
      mResolvedPath = theFile.string();
      return std::string{};
    });
  }

  void SyncSelection(const ResourcePreviewSpec &theSpec) {
    if (mSpec == theSpec) {
      return;
    }
    mSpec = theSpec;
    mAssets.mRoot = theSpec.mAssetRoot.empty() ? ProjectPath("assets").string() : theSpec.mAssetRoot.string();
    EnsureLinkIndex(theSpec.mAssetRoot);
    mLinkedParticles.clear();
    mLinkedReanims.clear();
    if (!theSpec.mResourceId.empty()) {
      if (const auto aFound = mParticleIndex.find(theSpec.mResourceId); aFound != mParticleIndex.end()) {
        mLinkedParticles = aFound->second;
      }
      if (const auto aFound = mReanimIndex.find(theSpec.mResourceId); aFound != mReanimIndex.end()) {
        mLinkedReanims = aFound->second;
      }
    }
    mSelectedLinkedParticle = 0;
    mSelectedLinkedReanim = 0;
    mImage.reset();
    mSimulation.Clear();
    mReanimDef = Definition(REANIMATOR_DEF_MAP);
    mResolvedPath.clear();
    mError.clear();

    if (theSpec.mKind == ResourcePreviewKind::Image) {
      mViewMode = 0;
      LoadImagePreview(theSpec);
    } else if (theSpec.mKind == ResourcePreviewKind::Particle) {
      mViewMode = 1;
      LoadParticleFile(ResolveEffectFile(theSpec.mAssetRoot, theSpec.mPath, "particles", ".xml"));
    } else if (theSpec.mKind == ResourcePreviewKind::Reanim) {
      mViewMode = 2;
      LoadReanimMetadataStub(ResolveEffectFile(theSpec.mAssetRoot, theSpec.mPath, "reanim", ".reanim"));
    }
  }

  void DrawImageView() {
    ImGui::Checkbox("Fit", &mFitImage);
    ImGui::SameLine();
    ImGui::BeginDisabled(mFitImage);
    ImGui::SetNextItemWidth(110.0f);
    ImGui::SliderFloat("Zoom", &mImageZoom, 0.25f, 4.0f, "%.2fx");
    ImGui::EndDisabled();
    if (mSpec.mCols > 1 || mSpec.mRows > 1) {
      ImGui::SameLine();
      ImGui::Checkbox("Cell grid", &mShowSpriteGrid);
    }
    ShowStatus(mError);
    if (!mImage) {
      if (mError.empty()) {
        ImGui::TextDisabled("Select an Image resource with a valid path.");
      }
      return;
    }

    const int aCelW = mImage->mWidth / std::max(1, mImage->mNumCols);
    const int aCelH = mImage->mHeight / std::max(1, mImage->mNumRows);
    if (mImage->mNumCols > 1 || mImage->mNumRows > 1) {
      ImGui::Text("%d × %d px · %d×%d cels (%d×%d)", mImage->mWidth, mImage->mHeight,
                  mImage->mNumCols, mImage->mNumRows, aCelW, aCelH);
    } else {
      ImGui::Text("%d × %d px", mImage->mWidth, mImage->mHeight);
    }
    if (!mResolvedPath.empty()) {
      ImGui::TextDisabled("%s", mResolvedPath.c_str());
    }

    const auto anAvail = ImGui::GetContentRegionAvail();
    const float aBoxW = std::max(anAvail.x, 60.0f);
    const float aBoxH = std::max(anAvail.y, 120.0f);
    ImGui::BeginChild("ImagePreviewCanvas", ImVec2(aBoxW, aBoxH), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
    const auto aRegion = ImGui::GetContentRegionAvail();
    float aScale = mImageZoom;
    if (mFitImage) {
      const float aFitX = aRegion.x / static_cast<float>(std::max(1, mImage->mWidth));
      const float aFitY = aRegion.y / static_cast<float>(std::max(1, mImage->mHeight));
      aScale = std::min({1.0f, aFitX, aFitY});
      if (aScale <= 0.0f) {
        aScale = 1.0f;
      }
    }
    const ImVec2 aDrawSize(static_cast<float>(mImage->mWidth) * aScale, static_cast<float>(mImage->mHeight) * aScale);
    const ImVec2 aPos = ImGui::GetCursorScreenPos();
    auto *aDraw = ImGui::GetWindowDrawList();
    constexpr int TILE = 12;
    const int aRows = static_cast<int>(std::ceil(aDrawSize.y / static_cast<float>(TILE)));
    const int aCols = static_cast<int>(std::ceil(aDrawSize.x / static_cast<float>(TILE)));
    for (int r = 0; r < aRows; ++r) {
      const auto aY0 = static_cast<float>(r * TILE);
      const float aY1 = std::min(static_cast<float>((r + 1) * TILE), aDrawSize.y);
      for (int c = 0; c < aCols; ++c) {
        const auto aX0 = static_cast<float>(c * TILE);
        const float aX1 = std::min(static_cast<float>((c + 1) * TILE), aDrawSize.x);
        const ImU32 aCol = ((r + c) % 2 == 0) ? IM_COL32(62, 66, 76, 255) : IM_COL32(42, 45, 54, 255);
        aDraw->AddRectFilled(ImVec2(aPos.x + aX0, aPos.y + aY0), ImVec2(aPos.x + aX1, aPos.y + aY1), aCol);
      }
    }
    ImGui::Image(static_cast<ImTextureID>(mImage->GetTexture()), aDrawSize);
    aDraw->AddRect(aPos, ImVec2(aPos.x + aDrawSize.x, aPos.y + aDrawSize.y), IM_COL32(120, 134, 152, 200));
    if (mShowSpriteGrid && (mImage->mNumCols > 1 || mImage->mNumRows > 1)) {
      for (int c = 1; c < mImage->mNumCols; ++c) {
        const float aX = aPos.x + aDrawSize.x * static_cast<float>(c) / static_cast<float>(mImage->mNumCols);
        aDraw->AddLine(ImVec2(aX, aPos.y), ImVec2(aX, aPos.y + aDrawSize.y), IM_COL32(255, 220, 96, 175));
      }
      for (int r = 1; r < mImage->mNumRows; ++r) {
        const float aY = aPos.y + aDrawSize.y * static_cast<float>(r) / static_cast<float>(mImage->mNumRows);
        aDraw->AddLine(ImVec2(aPos.x, aY), ImVec2(aPos.x + aDrawSize.x, aY), IM_COL32(255, 220, 96, 175));
      }
    }
    ImGui::EndChild();
  }

  void DrawParticleView() {
    if (mSpec.mKind == ResourcePreviewKind::Image && !mLinkedParticles.empty()) {
      const auto aCurrentName = mLinkedParticles[mSelectedLinkedParticle].filename().string();
      if (ImGui::BeginCombo("Particle", aCurrentName.c_str())) {
        for (size_t i = 0; i < mLinkedParticles.size(); ++i) {
          const auto aName = mLinkedParticles[i].filename().string();
          if (ImGui::Selectable(aName.c_str(), static_cast<int>(i) == mSelectedLinkedParticle)) {
            mSelectedLinkedParticle = static_cast<int>(i);
            LoadParticleFile(mLinkedParticles[i]);
          }
        }
        ImGui::EndCombo();
      }
    }
    mClock.Buttons();
    ImGui::SameLine();
    if (ImGui::Button("Restart")) {
      mParticleRestart = true;
    }
    ImGui::SameLine();
    ImGui::Text("%u active", mSimulation.Count());
    ImGui::SetNextItemWidth(120.0f);
    ImGui::SliderFloat("Zoom", &mSurface.mZoom, 0.25f, 4.0f, "%.2fx");
    ImGui::SameLine();
    ImGui::Checkbox("Checker", &mSurface.mChecker);
    ImGui::SameLine();
    ImGui::Checkbox("Grid", &mSurface.mGrid);
    if (!mResolvedPath.empty()) {
      ImGui::TextDisabled("%s", mResolvedPath.c_str());
    }
    ShowStatus(mError);
    ShowStatus(mAssets.Status());

    mSurface.Begin();
    if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      mSimulation.Move(mSurface.Mouse());
      if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || mSimulation.IsDead()) {
        mParticleRestart = true;
      }
    }
    if (mParticleDirty || mParticleRestart) {
      const int aReplay = mParticleRestart ? 0 : mSimulation.mAge;
      GuiAction(mError, [&] {
        mSimulation.Clear();
        mAssets.Refresh();
        mSimulation.Reset(mParticleDef, mAssets, aReplay);
        return std::string{};
      });
      mParticleDirty = mParticleRestart = false;
    }
    mSimulation.Update(mClock.Ticks());
    auto aGraphics = mSurface.Graphics();
    mSimulation.Draw(aGraphics, mVisibility, -1);
    mSurface.Display();
  }

  void DrawReanimStub() {
    // TODO: Replace this stub with live Reanimation playback using Reanimator + PreviewSurface.
    if (mSpec.mKind == ResourcePreviewKind::Image && !mLinkedReanims.empty()) {
      const auto aCurrentName = mLinkedReanims[mSelectedLinkedReanim].filename().string();
      if (ImGui::BeginCombo("Reanim", aCurrentName.c_str())) {
        for (size_t i = 0; i < mLinkedReanims.size(); ++i) {
          const auto aName = mLinkedReanims[i].filename().string();
          if (ImGui::Selectable(aName.c_str(), static_cast<int>(i) == mSelectedLinkedReanim)) {
            mSelectedLinkedReanim = static_cast<int>(i);
            LoadReanimMetadataStub(mLinkedReanims[i]);
          }
        }
        ImGui::EndCombo();
      }
    }
    ImGui::BeginDisabled(true);
    ImGui::Button("Play");
    ImGui::SameLine();
    ImGui::Button("Step frame");
    ImGui::SameLine();
    ImGui::Button("Restart");
    ImGui::EndDisabled();

    if (!mResolvedPath.empty()) {
      ImGui::TextDisabled("%s", mResolvedPath.c_str());
      const auto &aTracks = mReanimDef.Get<Definitions>("track");
      ImGui::Text("%.3g FPS · %zu tracks", static_cast<double>(mReanimDef.Get<float>("fps")), aTracks.size());
    }
    ShowStatus(mError);

    const auto anAvail = ImGui::GetContentRegionAvail();
    const ImVec2 aSize(std::max(anAvail.x, 80.0f), std::max(anAvail.y, 160.0f));
    const ImVec2 aMin = ImGui::GetCursorScreenPos();
    const ImVec2 aMax(aMin.x + aSize.x, aMin.y + aSize.y);
    ImGui::InvisibleButton("ReanimStubCanvas", aSize);
    auto *aDraw = ImGui::GetWindowDrawList();
    aDraw->AddRectFilled(aMin, aMax, IM_COL32(28, 31, 38, 255));
    aDraw->AddRect(aMin, aMax, IM_COL32(100, 112, 130, 180));
    constexpr const char *STUB_TEXT = "Reanim inline preview (stub — not yet implemented)";
    const auto aTextSize = ImGui::CalcTextSize(STUB_TEXT);
    aDraw->AddText(ImVec2(aMin.x + std::max(8.0f, (aSize.x - aTextSize.x) * 0.5f),
                          aMin.y + std::max(8.0f, (aSize.y - aTextSize.y) * 0.5f)),
                   IM_COL32(180, 190, 205, 220), STUB_TEXT);
  }

  void Draw(const ResourcePreviewSpec &theSpec) {
    SyncSelection(theSpec);
    ImGui::SeparatorText("Inline preview");
    if (theSpec.mKind == ResourcePreviewKind::None) {
      ImGui::TextDisabled("Select an Image, Particle, or Reanim resource to preview.");
      return;
    }

    if (theSpec.mKind == ResourcePreviewKind::Image && (!mLinkedParticles.empty() || !mLinkedReanims.empty())) {
      if (ImGui::RadioButton("Image", mViewMode == 0)) {
        mViewMode = 0;
        LoadImagePreview(mSpec);
      }
      if (!mLinkedParticles.empty()) {
        ImGui::SameLine();
        const auto aLabel = std::format("Particle ({})", mLinkedParticles.size());
        if (ImGui::RadioButton(aLabel.c_str(), mViewMode == 1)) {
          mViewMode = 1;
          LoadParticleFile(mLinkedParticles[mSelectedLinkedParticle]);
        }
      }
      if (!mLinkedReanims.empty()) {
        ImGui::SameLine();
        const auto aLabel = std::format("Reanim stub ({})", mLinkedReanims.size());
        if (ImGui::RadioButton(aLabel.c_str(), mViewMode == 2)) {
          mViewMode = 2;
          LoadReanimMetadataStub(mLinkedReanims[mSelectedLinkedReanim]);
        }
      }
    }

    if (mViewMode == 1) {
      DrawParticleView();
    } else if (mViewMode == 2) {
      DrawReanimStub();
    } else {
      DrawImageView();
    }
  }
};

} // namespace

struct EffectEditors::State {
  ParticleEditor mParticle;
  TrailEditor mTrail;
  ResourceInlinePreview mResourcePreview;

  explicit State(Sexy::SexyAppBase &theApp) : mParticle(theApp), mTrail(theApp), mResourcePreview(theApp) {}
};

EffectEditors::EffectEditors(Sexy::SexyAppBase &theApp) : mState(std::make_unique<State>(theApp)) {}
EffectEditors::~EffectEditors() = default;

void EffectEditors::ParticleTab() {
  mState->mParticle.Draw();
}

void EffectEditors::TrailTab() {
  mState->mTrail.Draw();
}

void EffectEditors::ResourcePreview(const ResourcePreviewSpec &theSpec) {
  mState->mResourcePreview.Draw(theSpec);
}

} // namespace Tools
