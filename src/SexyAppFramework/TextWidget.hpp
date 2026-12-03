#pragma once

#include <array>
#include <string>
#include <vector>

#include "Color.hpp"
#include "Graphics.hpp"
#include "KeyCodes.hpp"
#include "ScrollListener.hpp"
#include "Widget.hpp"

namespace Sexy {

class ScrollbarWidget;
class Font;

class TextWidget : public Widget, public ScrollListener {
public:
  Font *mFont = nullptr;
  ScrollbarWidget *mScrollbar = nullptr;

  std::vector<std::string> mLogicalLines;
  std::vector<std::string> mPhysicalLines;
  std::vector<int> mLineMap;
  double mPosition = 0;
  double mPageSize = 0;
  bool mStickToBottom = true;
  std::array<std::array<int, 2>, 2> mHiliteArea{};
  int mMaxLines = 2048;

  TextWidget();

  virtual std::vector<std::string> GetLines();
  virtual void SetLines(std::vector<std::string> theNewLines);
  virtual void Clear();
  virtual void DrawColorString(Graphics *g, const std::string &theString, int x, int y, bool theUseColors);
  virtual void DrawColorStringHilited(
      Graphics *g, const std::string &theString, int x, int y, int theStartPos, int theEndPos);
  virtual int GetStringIndex(const std::string &theString, int thePixel);

  virtual int GetColorStringWidth(const std::string &theString);
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  virtual Color GetLastColor(const std::string &theString);
  virtual void AddToPhysicalLines(int theIdx, const std::string &theLine);

  virtual void AddLine(const std::string &theLine);
  virtual bool SelectionReversed();
  virtual void GetSelectedIndices(int theLineIdx, int *theIndices);
  void Draw(Graphics *g) override;
  void ScrollPosition(int theId, double thePosition) override;
  virtual void GetTextIndexAt(int x, int y, int *thePosArray);
  virtual std::string GetSelection();

  void MouseDown(int x, int y, int theClickCount) override;
  void MouseDrag(int x, int y) override;

  void KeyDown(KeyCode theKey) override;
};

} // namespace Sexy
