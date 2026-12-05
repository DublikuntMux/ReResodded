#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>

#include "Files.hpp"

namespace Sexy {
class SexyAppBase;
}

namespace Tools {

enum class Picker { Open,
                    Save,
                    Folder };

enum class ResourcePreviewKind { None,
                                 Image,
                                 Particle,
                                 Reanim };

struct ResourcePreviewSpec {
  ResourcePreviewKind mKind = ResourcePreviewKind::None;
  fs::path mAssetRoot;
  fs::path mPath;
  fs::path mAlphaImagePath;
  std::string mResourceId;
  int mCols = 1;
  int mRows = 1;

  bool operator==(const ResourcePreviewSpec &) const = default;
};

void PathInput(const char *theLabel, std::string &thePath, Picker thePicker = Picker::Open);
void ShowStatus(const std::string &theStatus);
void GuiAction(std::string &theStatus, const std::function<std::string()> &theAction);
fs::path ProjectPath(const fs::path &theRelative);

class EffectEditors {
public:
  explicit EffectEditors(Sexy::SexyAppBase &theApp);
  ~EffectEditors();
  EffectEditors(const EffectEditors &) = delete;
  EffectEditors &operator=(const EffectEditors &) = delete;

  void ParticleTab();
  void TrailTab();
  void ResourcePreview(const ResourcePreviewSpec &theSpec);

private:
  struct State;
  std::unique_ptr<State> mState;
};

} // namespace Tools
