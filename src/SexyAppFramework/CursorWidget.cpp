#include "CursorWidget.hpp"

#include "Graphics.hpp"
#include "Image.hpp"
#include "Point.hpp"

using namespace Sexy;

CursorWidget::CursorWidget() {
  mMouseVisible = false;
}

void CursorWidget::Draw(Graphics *g) {
  if (mImage != nullptr) {
    g->DrawImage(mImage, 0, 0);
  }
}

void CursorWidget::SetImage(Image *theImage) {
  mImage = theImage;
  if (mImage != nullptr) {
    Resize(mX, mY, theImage->mWidth, theImage->mHeight);
  }
}

Point CursorWidget::GetHotspot() const {
  if (mImage == nullptr) {
    return {0, 0};
  }
  return {mImage->GetWidth() / 2, mImage->GetHeight() / 2};
}
