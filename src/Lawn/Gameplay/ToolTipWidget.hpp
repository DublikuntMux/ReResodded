#pragma once

#include <string>
#include <vector>
namespace Sexy {
class Graphics;
}

class ToolTipWidget {
public:
  std::string mTitle;
  std::string mLabel;
  std::string mWarningText;
  int mX = 0;
  int mY = 0;
  int mWidth = 0;
  int mHeight = 0;
  bool mVisible = true;
  bool mCenter = false;
  int mMinLeft = 0;
  int mMaxBottom;
  int mGetsLinesWidth = 0;
  int mWarningFlashCounter = 0;
  std::vector<std::string> mCachedLines;
  std::vector<int> mCachedLineWidths;
  int mTitleWidth = 0;
  int mWarningWidth = 0;

  ToolTipWidget();

  /// @brief Draw the Tooltip
  /// @param g Graphics object
  void Draw(Sexy::Graphics *g);
  /// @brief Set the label of the ToolTip
  /// @param theLabel The string containing the translation key
  void SetLabel(const std::string &theLabel);
  /// @brief Set the title of the ToolTip
  /// @param theTitle The string containing the translation key
  void SetTitle(const std::string &theTitle);
  /// @brief Set the warning text of the ToolTip
  /// @param theWarningText The string containing the translation key
  void SetWarningText(const std::string &theWarningText);
  /// @brief Calculate the new size of the ToolTip based on text
  void CalculateSize();
  /// @brief Get all the lines of the ToolTip
  /// @param theLines Vector to be filled with lines
  void GetLines(std::vector<std::string> &theLines);
  /// @brief Set the flashing counter
  void FlashWarning() {
    mWarningFlashCounter = 70;
  }
  /// @brief Update the ToolTip
  void Update() {
    if (mWarningFlashCounter > 0) {
      mWarningFlashCounter--;
    }
  }
  /// @brief Set the ToolTip's position
  void SetPosition(int theX, int theY) {
    mX = theX;
    mY = theY;
  }
};
