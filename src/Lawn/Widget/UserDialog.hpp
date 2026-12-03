#pragma once

#include <memory>
#include <string>

#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/ListListener.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SliderListener.hpp"
#include "Widget/LawnDialog.hpp"

namespace Sexy {
class ListWidget;
class Slider;
}; // namespace Sexy

class UserDialog : public LawnDialog, public Sexy::ListListener, public Sexy::SliderListener {
protected:
  static constexpr int USER_DIALOG_RENAME_USER = 0;
  static constexpr int USER_DIALOG_DELETE_USER = 1;
  static constexpr int USER_DIALOG_LIST_SLIDER = 2;

public:
  static constexpr Sexy::DialogKey KEY{};

  std::unique_ptr<Sexy::ListWidget> mUserList;
  std::unique_ptr<Sexy::DialogButton> mRenameButton;
  std::unique_ptr<Sexy::DialogButton> mDeleteButton;
  std::unique_ptr<Sexy::Slider> mListSlider;
  int mNumUsers = 0;

  explicit UserDialog(LawnApp *theApp);
  ~UserDialog() override;

  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  int GetPreferredHeight(int theWidth) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void ListClicked(int theId, int theIdx, int theClickCount) override;
  void ListClosed(int /*theId*/) override {
  }
  void ListHiliteChanged(int /*theId*/, int /*theOldIdx*/, int /*theNewIdx*/) override {
  }
  void SliderVal(int /*theId*/, double /*theVal*/) override {
  }
  void ButtonDepress(int theId) override;
  void MouseWheel(int theDelta) override;
  void Draw(Sexy::Graphics *g) override;
  void Update() override;
  void FinishDeleteUser();
  void FinishRenameUser(const std::string &theNewName) const;
  std::string GetSelName() const;

protected:
  void OnDialogResult(int theResult) override;
};
