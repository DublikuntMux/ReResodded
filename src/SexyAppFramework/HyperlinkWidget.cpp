#include "HyperlinkWidget.hpp"

#include <memory>

#include "ButtonWidget.hpp"
#include "Graphics.hpp"
#include "SysFont.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

HyperlinkWidget::HyperlinkWidget(int theId, ButtonListener *theButtonListener)
    : ButtonWidget(theId, theButtonListener), mColor(255, 255, 255), mOverColor(255, 255, 255) {
  mDoFinger = true;
}

void HyperlinkWidget::Draw(Graphics *g) {
  if (mFont == nullptr) {
    mFont = std::make_unique<SysFont>(mWidgetManager->mApp, "Arial Unicode MS", 10); // baz changed
  }

  int const aLabelWidth = mFont->StringWidth(mLabel);
  int const aFontX = (mWidth - aLabelWidth) / 2;
  int const aFontY = (mHeight + mFont->GetAscent()) / 2 - 1;

  if (mIsOver) {
    g->SetColor(mOverColor);
  } else {
    g->SetColor(mColor);
  }

  g->SetFont(mFont.get());
  g->DrawString(mLabel, aFontX, aFontY);

  for (int i = 0; i < mUnderlineSize; i++) {
    g->FillRect(aFontX, aFontY + mUnderlineOffset + i, aLabelWidth, 1);
  }
}

void HyperlinkWidget::MouseEnter() {
  ButtonWidget::MouseEnter();

  MarkDirtyFull();
}

void HyperlinkWidget::MouseLeave() {
  ButtonWidget::MouseLeave();

  MarkDirtyFull();
}
