#pragma once

#include <memory>
#include <string>

#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EditListener.hpp"
#include "SexyAppFramework/EditWidget.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "Widget/LawnDialog.hpp"

class NewUserDialog : public LawnDialog, public Sexy::EditListener {
public:
  static constexpr Sexy::DialogKey CREATE_KEY{};
  static constexpr Sexy::DialogKey RENAME_KEY{};

  std::unique_ptr<Sexy::EditWidget> mNameEditWidget;

  NewUserDialog(LawnApp *theApp, bool theIsRename);

  int GetPreferredHeight(int theWidth) override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void Draw(Sexy::Graphics *g) override;
  void EditWidgetText(int theId, const std::string &theString) override;
  bool AllowKey(int /*theId*/, Sexy::KeyCode /*theKey*/) override {
    return true;
  }
  bool AllowChar(int /*theId*/, SexyChar theChar) override;
  bool AllowText(int /*theId*/, const std::string & /*theText*/) override {
    return true;
  }
  std::string GetName() const;
  void SetName(const std::string &theName) const;
  void ShowNameError(const std::string &theHeader, const std::string &theBody);

protected:
  void OnDialogResult(int theResult) override;

private:
  const bool mIsRename;
};
