#pragma once

#include <string>
#include <vector>

#include "Color.hpp"
#include "Graphics.hpp"
#include "ScrollListener.hpp"
#include "Widget.hpp"

namespace Sexy {

using ColorVector = std::vector<Color>;

class ScrollbarWidget;
class ListListener;
class Font;

class ListWidget : public Widget, public ScrollListener {
public:
  static constexpr int JUSTIFY_LEFT = 0;
  static constexpr int JUSTIFY_CENTER = 1;
  static constexpr int JUSTIFY_RIGHT = 2;

  static constexpr int COLOR_BKG = 0;
  static constexpr int COLOR_OUTLINE = 1;
  static constexpr int COLOR_TEXT = 2;
  static constexpr int COLOR_HILITE = 3;
  static constexpr int COLOR_SELECT = 4;
  static constexpr int COLOR_SELECT_TEXT = 5;

  int mId;
  Font *mFont;
  ScrollbarWidget *mScrollbar = nullptr;
  int mJustify = JUSTIFY_LEFT;

  std::vector<std::string> mLines;
  ColorVector mLineColors;
  double mPosition = 0;
  double mPageSize = 0;
  int mHiliteIdx = -1;
  int mSelectIdx = -1;
  ListListener *mListListener;
  ListWidget *mParent = nullptr;
  ListWidget *mChild = nullptr;
  bool mSortFromChild = false;
  bool mDrawOutline = true;
  int mMaxNumericPlaces = 0;
  int mItemHeight;

  bool mDrawSelectWhenHilited = false;
  bool mDoFingerWhenHilited = true;

  void SetHilite(int theHiliteIdx, bool theNotifyListener = false);

  ListWidget(int theId, Font *theFont, ListListener *theListListener);

  void RemovedFromManager(WidgetManager *theManager) override;

  virtual std::string GetSortKey(int theIdx);
  virtual void Sort(bool theAscending);
  virtual std::string GetStringAt(int theIdx);
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  virtual int AddLine(const std::string &theLine, bool theAlphabetical);
  virtual void SetLine(int theIdx, const std::string &theString);
  virtual int GetLineCount();
  virtual int GetLineIdx(const std::string &theLine);
  virtual void SetColor(const std::string &theLine, const Color &theColor);
  void SetColor(int theIdx, const Color &theColor) override;
  virtual void SetLineColor(int theIdx, const Color &theColor);
  virtual void RemoveLine(int theIdx);
  virtual void RemoveAll();
  virtual int GetOptimalWidth();
  virtual int GetOptimalHeight();
  void OrderInManagerChanged() override;
  void Draw(Graphics *g) override;
  void ScrollPosition(int theId, double thePosition) override;
  void MouseMove(int x, int y) override;
  void MouseWheel(int theDelta) override;
  void MouseDown(int x, int y, int theClickCount) override {
    Widget::MouseDown(x, y, theClickCount);
  }
  void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;
  void MouseLeave() override;
  virtual void SetSelect(int theSelectIdx);
};

} // namespace Sexy
