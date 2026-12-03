#pragma once

#include <cstdint>
#include <list>

#include "Flags.hpp"
#include "Point.hpp"
#include "Rect.hpp"

namespace Sexy {

class Graphics;
class Widget;
class WidgetManager;

using WidgetList = std::list<Widget *>;

class WidgetContainer {
public:
  WidgetList mWidgets;
  WidgetManager *mWidgetManager = nullptr;
  WidgetContainer *mParent = nullptr;

  bool mUpdateIteratorModified = false;
  WidgetList::iterator mUpdateIterator;
  uint32_t mLastWMUpdateCount = 0;
  int mUpdateCnt = 0;
  bool mDirty = false;
  int mX = 0;
  int mY = 0;
  int mWidth = 0;
  int mHeight = 0;
  bool mHasAlpha = false;
  bool mClip = true;
  FlagsMod mWidgetFlagsMod;
  int mPriority = 0;
  int mZOrder = 0;

  Widget *GetWidgetAtHelper(int x, int y, unsigned int theFlags, bool *theFound, int *theWidgetX, int *theWidgetY);
  bool IsBelowHelper(Widget *theWidget1, Widget *theWidget2, bool *theFound);
  void InsertWidgetHelper(const WidgetList::iterator &theWhere, Widget *theWidget);

  WidgetContainer();
  virtual ~WidgetContainer();
  WidgetContainer(const WidgetContainer &) = delete;
  WidgetContainer &operator=(const WidgetContainer &) = delete;

  virtual Rect GetRect();
  virtual bool Intersects(WidgetContainer *theWidget);

  virtual void AddWidget(Widget *theWidget);
  virtual void RemoveWidget(Widget *theWidget);
  virtual bool HasWidget(Widget *theWidget);
  virtual void DisableWidget(Widget *theWidget);
  virtual void RemoveAllWidgets();

  virtual void SetFocus(Widget *theWidget);
  virtual bool IsBelow(Widget *theWidget1, Widget *theWidget2);
  virtual void MarkAllDirty();
  virtual void BringToFront(Widget *theWidget);
  virtual void BringToBack(Widget *theWidget);
  virtual void PutBehind(Widget *theWidget, Widget *theRefWidget);
  virtual void PutInfront(Widget *theWidget, Widget *theRefWidget);
  virtual Point GetAbsPos(); // relative to top level

  virtual void MarkDirty();
  virtual void MarkDirtyFull();
  virtual void MarkDirtyFull(WidgetContainer *theWidget);
  virtual void MarkDirty(WidgetContainer *theWidget);

  virtual void AddedToManager(WidgetManager *theWidgetManager);
  virtual void RemovedFromManager(WidgetManager *theWidgetManager);

  virtual void Update();
  virtual void UpdateAll(ModalFlags *theFlags);
  virtual void UpdateF(float theFrac);
  virtual void UpdateFAll(ModalFlags *theFlags, float theFrac);
  virtual void Draw(Graphics *g);
  virtual void DrawAll(ModalFlags *theFlags, Graphics *g);
  virtual void SysColorChangedAll();
  virtual void SysColorChanged();
};
}; // namespace Sexy
