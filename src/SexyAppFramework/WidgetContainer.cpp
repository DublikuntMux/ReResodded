#include "WidgetContainer.hpp"

#include <algorithm>
#include <cstdint>

#include "Debug.hpp"
#include "Flags.hpp"
#include "Point.hpp"
#include "Rect.hpp"
#include "Widget.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

WidgetContainer::WidgetContainer() {
  mUpdateIterator = mWidgets.end();
}

WidgetContainer::~WidgetContainer() {
  // call RemoveWidget before you delete it!
  DebugAssert([&] { return mParent == nullptr; });
  DebugAssert([&] { return mWidgets.empty(); });
}

void WidgetContainer::RemoveAllWidgets() {
  while (!mWidgets.empty()) {
    RemoveWidget(mWidgets.front());
  }
}

Rect WidgetContainer::GetRect() {
  return {mX, mY, mWidth, mHeight};
}

bool WidgetContainer::Intersects(WidgetContainer *theWidget) {
  return GetRect().Intersects(theWidget->GetRect());
}

void WidgetContainer::AddWidget(Widget *theWidget) {
  if (std::ranges::find(mWidgets, theWidget) == mWidgets.end()) {
    InsertWidgetHelper(mWidgets.end(), theWidget);
    theWidget->mWidgetManager = mWidgetManager;
    theWidget->mParent = this;

    if (mWidgetManager != nullptr) {
      theWidget->AddedToManager(mWidgetManager);
      theWidget->MarkDirtyFull();
      mWidgetManager->RehupMouse();
    }

    MarkDirty();
  }
}

bool WidgetContainer::HasWidget(Widget *theWidget) {
  return std::ranges::find(mWidgets, theWidget) != mWidgets.end();
}

void WidgetContainer::RemoveWidget(Widget *theWidget) {
  auto anItr = std::ranges::find(mWidgets, theWidget);
  if (anItr != mWidgets.end()) {
    theWidget->WidgetRemovedHelper();
    theWidget->mParent = nullptr;

    bool const aErasedCur = (anItr == mUpdateIterator);
    mWidgets.erase(anItr++);
    if (aErasedCur) {
      mUpdateIterator = anItr;
      mUpdateIteratorModified = true;
    }
  }
}

Widget *WidgetContainer::GetWidgetAtHelper(int x, int y, unsigned int theFlags, bool *theFound, int *theWidgetX, int *theWidgetY) {
  bool aBelowModal = false;

  ModFlags(theFlags, mWidgetFlagsMod);

  auto anItr = mWidgets.rbegin();
  while (anItr != mWidgets.rend()) {
    Widget *aWidget = *anItr;

    unsigned int aCurFlags = theFlags;
    ModFlags(aCurFlags, aWidget->mWidgetFlagsMod);
    if (aBelowModal) {
      ModFlags(aCurFlags, mWidgetManager->mBelowModalFlagsMod);
    }

    if (((aCurFlags & WIDGETFLAGS_ALLOW_MOUSE) != 0) && aWidget->mVisible) {
      if (!aWidget->mWidgets.empty()) {
        bool aChildFound = false;
        Widget *aCheckWidget = aWidget->GetWidgetAtHelper(
            x - aWidget->mX, y - aWidget->mY, aCurFlags, &aChildFound, theWidgetX, theWidgetY);
        if ((aCheckWidget != nullptr) || aChildFound) {
          *theFound = true;
          return aCheckWidget;
        }
      }

      if (aWidget->mMouseVisible && aWidget->GetInsetRect().Contains(x, y)) {
        *theFound = true;

        if (aWidget->IsPointVisible(x - aWidget->mX, y - aWidget->mY)) {
          if (theWidgetX) {
            *theWidgetX = x - aWidget->mX;
          }
          if (theWidgetY) {
            *theWidgetY = y - aWidget->mY;
          }
          return aWidget;
        }
      }
    }

    aBelowModal |= aWidget == mWidgetManager->mBaseModalWidget;

    ++anItr;
  }

  *theFound = false;
  return nullptr;
}

bool WidgetContainer::IsBelowHelper(Widget *theWidget1, Widget *theWidget2, bool *theFound) {
  auto anItr = mWidgets.begin();
  while (anItr != mWidgets.end()) {
    Widget *aWidget = *anItr;

    if (aWidget == theWidget1) {
      *theFound = true;
      return true;
    }
    if (aWidget == theWidget2) {
      *theFound = true;
      return false;
    }

    bool const aResult = aWidget->IsBelowHelper(theWidget1, theWidget2, theFound);
    if (*theFound) {
      return aResult;
    }

    ++anItr;
  }

  return false;
}

bool WidgetContainer::IsBelow(Widget *theWidget1, Widget *theWidget2) {
  bool aFound = false;
  return IsBelowHelper(theWidget1, theWidget2, &aFound);
}

void WidgetContainer::MarkAllDirty() {
  MarkDirty();

  auto anItr = mWidgets.begin();
  while (anItr != mWidgets.end()) {
    (*anItr)->mDirty = true;
    (*anItr)->MarkAllDirty();
    ++anItr;
  }
}

void WidgetContainer::InsertWidgetHelper(const WidgetList::iterator &theWhere, Widget *theWidget) {
  // Search forwards
  WidgetList::iterator anItr = theWhere;
  while (anItr != mWidgets.end()) {
    Widget const *aWidget = *anItr;
    if (aWidget->mZOrder >= theWidget->mZOrder) {
      if (anItr != mWidgets.begin()) {
        auto anItr2 = anItr;
        anItr2--;
        aWidget = *anItr2;
        if (aWidget->mZOrder > theWidget->mZOrder) { // need to search backwards
          break;
        }
      }

      mWidgets.insert(anItr, theWidget);
      return;
    }
    ++anItr;
  }

  // Search backwards
  while (anItr != mWidgets.begin()) {
    --anItr;
    Widget const *aWidget = *anItr;
    if (aWidget->mZOrder <= theWidget->mZOrder) {
      mWidgets.insert(++anItr, theWidget);
      return;
    }
  }

  // It goes at the beginning
  mWidgets.push_front(theWidget);
}

void WidgetContainer::BringToFront(Widget *theWidget) {
  auto const anItr = std::ranges::find(mWidgets, theWidget);
  if (anItr != mWidgets.end()) {
    if (anItr == mUpdateIterator) {
      mUpdateIterator++;
      mUpdateIteratorModified = true;
    }

    mWidgets.erase(anItr);
    InsertWidgetHelper(mWidgets.end(), theWidget);

    theWidget->OrderInManagerChanged();
  }
}

void WidgetContainer::BringToBack(Widget *theWidget) {
  auto const anItr = std::ranges::find(mWidgets, theWidget);
  if (anItr != mWidgets.end()) {
    if (anItr == mUpdateIterator) {
      mUpdateIterator++;
      mUpdateIteratorModified = true;
    }

    mWidgets.erase(anItr);
    InsertWidgetHelper(mWidgets.begin(), theWidget);

    theWidget->OrderInManagerChanged();
  }
}

void WidgetContainer::PutBehind(Widget *theWidget, Widget *theRefWidget) {
  auto anItr = std::ranges::find(mWidgets, theWidget);
  if (anItr != mWidgets.end()) {
    if (anItr == mUpdateIterator) {
      mUpdateIterator++;
      mUpdateIteratorModified = true;
    }

    mWidgets.erase(anItr);
    anItr = std::ranges::find(mWidgets, theRefWidget);
    InsertWidgetHelper(anItr, theWidget);

    theWidget->OrderInManagerChanged();
  }
}

void WidgetContainer::PutInfront(Widget *theWidget, Widget *theRefWidget) {
  auto anItr = std::ranges::find(mWidgets, theWidget);
  if (anItr != mWidgets.end()) {
    if (anItr == mUpdateIterator) {
      mUpdateIterator++;
      mUpdateIteratorModified = true;
    }

    mWidgets.erase(anItr);
    anItr = std::ranges::find(mWidgets, theRefWidget);
    if (anItr != mWidgets.end()) {
      anItr++;
    }
    InsertWidgetHelper(anItr, theWidget);

    theWidget->OrderInManagerChanged();
  }
}

Point WidgetContainer::GetAbsPos() // relative to top level
{
  if (mParent == nullptr) {
    return {mX, mY};
  }
  return Point(mX, mY) + mParent->GetAbsPos();
}

void WidgetContainer::AddedToManager(WidgetManager *theWidgetManager) {
  auto anItr = mWidgets.begin();
  while (anItr != mWidgets.end()) {
    Widget *aWidget = *anItr;

    aWidget->mWidgetManager = theWidgetManager;
    aWidget->AddedToManager(theWidgetManager);
    ++anItr;

    MarkDirty();
  }
}

void WidgetContainer::RemovedFromManager(WidgetManager *theWidgetManager) {
  for (auto *aWidget : mWidgets) {
    theWidgetManager->DisableWidget(aWidget);
    aWidget->RemovedFromManager(theWidgetManager);
    aWidget->mWidgetManager = nullptr;
  }

  if (theWidgetManager->mPopupCommandWidget == this) {
    theWidgetManager->mPopupCommandWidget = nullptr;
  }
}

void WidgetContainer::MarkDirty() {
  if (mParent != nullptr) {
    mParent->MarkDirty(this);
  } else {
    mDirty = true;
  }
}

void WidgetContainer::MarkDirtyFull() {
  if (mParent != nullptr) {
    mParent->MarkDirtyFull(this);
  } else {
    mDirty = true;
  }
}

void WidgetContainer::MarkDirtyFull(WidgetContainer *theWidget) {
  // Mark all things dirty that are under or over this widget

  // Mark ourselves dirty
  MarkDirtyFull();

  theWidget->mDirty = true;

  // Top-level windows are treated differently, as marking a child dirty always
  //  causes a parent redraw which always causes all children to redraw
  if (mParent != nullptr) {
    return;
  }

  auto const aFoundWidgetItr = std::ranges::find(mWidgets, theWidget);
  if (aFoundWidgetItr == mWidgets.end()) {
    return;
  }

  Rect const aScreenRect = (mWidgetManager != nullptr) ? mWidgetManager->mMouseDestRect : Rect(0, 0, mWidth, mHeight);
  auto anItr = aFoundWidgetItr;
  if (anItr != mWidgets.begin()) {
    anItr--;

    for (;;) {
      Widget *aWidget = *anItr;

      if (aWidget->mVisible) {
        if ((!aWidget->mHasTransparencies) && (!aWidget->mHasAlpha)) {
          // Clip the widget's bounds to the screen and check if it fully overlapped by this non-transparent widget underneath it
          // If it is fully overlapped then we can stop marking dirty underneath it since it's not transparent.
          Rect const aRect = Rect(theWidget->mX, theWidget->mY, theWidget->mWidth, theWidget->mHeight)
                                 .Intersection(aScreenRect);
          if ((aWidget->Contains(aRect.mX, aRect.mY) &&
               aWidget->Contains(aRect.mX + aRect.mWidth - 1, aRect.mY + aRect.mHeight - 1))) {
            // If this widget is fully contained within a lower widget, there is no need to dig down
            // any deeper.
            aWidget->MarkDirty();
            break;
          }
        }

        if (!aWidget->mClip || !theWidget->mClip || aWidget->Intersects(theWidget)) {
          MarkDirty(aWidget);
        }
      }

      if (anItr == mWidgets.begin()) {
        break;
      }

      --anItr;
    }
  }

  anItr = aFoundWidgetItr;
  while (anItr != mWidgets.end()) {
    Widget *aWidget = *anItr;
    if (aWidget->mVisible && (!theWidget->mClip || !aWidget->mClip || aWidget->Intersects(theWidget))) {
      MarkDirty(aWidget);
    }

    ++anItr;
  }
}

void WidgetContainer::MarkDirty(WidgetContainer *theWidget) {
  if (theWidget->mDirty) {
    return;
  }

  // Only mark things dirty that are on top of this widget
  // Mark ourselves dirty
  MarkDirty();

  theWidget->mDirty = true;

  // Top-level windows are treated differently, as marking a child dirty always
  //  causes a parent redraw which always causes all children to redraw
  if (mParent != nullptr) {
    return;
  }

  if (theWidget->mHasAlpha) {
    MarkDirtyFull(theWidget);
  } else {
    bool aFound = false;
    auto anItr = mWidgets.begin();
    while (anItr != mWidgets.end()) {
      Widget *aWidget = *anItr;
      if (aWidget == theWidget) {
        aFound = true;
      } else if (aFound && aWidget->mVisible && (!theWidget->mClip || !aWidget->mClip || aWidget->Intersects(theWidget))) {
        MarkDirty(aWidget);
      }

      ++anItr;
    }
  }
}

void WidgetContainer::Update() {
  mUpdateCnt++;
}

void WidgetContainer::UpdateAll(ModalFlags *theFlags) {
  AutoModalFlags const anAutoModalFlags(theFlags, mWidgetFlagsMod);

  if ((theFlags->GetFlags() & WIDGETFLAGS_MARK_DIRTY) != 0) {
    MarkDirty();
  }

  // Can update?
  WidgetManager const *aWidgetManager = mWidgetManager;
  if (aWidgetManager == nullptr) {
    return;
  }

  if (((theFlags->GetFlags() & WIDGETFLAGS_UPDATE) != 0) && (mLastWMUpdateCount != static_cast<uint32_t>(mWidgetManager->mUpdateCnt))) {
    mLastWMUpdateCount = mWidgetManager->mUpdateCnt;
    Update();
  }

  mUpdateIterator = mWidgets.begin();

  while (mUpdateIterator != mWidgets.end()) {
    mUpdateIteratorModified = false;

    Widget *aWidget = *mUpdateIterator;
    if (aWidget == aWidgetManager->mBaseModalWidget) {
      theFlags->mIsOver = true;
    }

    aWidget->UpdateAll(theFlags);

    if (!mUpdateIteratorModified) {
      ++mUpdateIterator;
    }
  }

  mUpdateIteratorModified = true; // prevent incrementing iterator off the end of the list
}

void WidgetContainer::UpdateF(float theFrac) {
}

void WidgetContainer::UpdateFAll(ModalFlags *theFlags, float theFrac) {
  AutoModalFlags const anAutoModalFlags(theFlags, mWidgetFlagsMod);

  // Can update?
  if ((theFlags->GetFlags() & WIDGETFLAGS_UPDATE) != 0) {
    UpdateF(theFrac);
  }

  mUpdateIterator = mWidgets.begin();
  while (mUpdateIterator != mWidgets.end()) {
    mUpdateIteratorModified = false;

    Widget *aWidget = *mUpdateIterator;
    if (aWidget == mWidgetManager->mBaseModalWidget) {
      theFlags->mIsOver = true;
    }

    aWidget->UpdateFAll(theFlags, theFrac);

    if (!mUpdateIteratorModified) {
      ++mUpdateIterator;
    }
  }

  mUpdateIteratorModified = true; // prevent incrementing iterator off the end of the list
}

void WidgetContainer::Draw(Graphics *g) {
}

void WidgetContainer::DrawAll(ModalFlags *theFlags, Graphics *g) {
  if (mPriority > mWidgetManager->mMinDeferredOverlayPriority) {
    mWidgetManager->FlushDeferredOverlayWidgets(mPriority);
  }

  AutoModalFlags const anAutoModalFlags(theFlags, mWidgetFlagsMod);

  if (mClip && (theFlags->GetFlags() & WIDGETFLAGS_CLIP) != 0) {
    g->ClipRect(0, 0, mWidth, mHeight);
  }

  if (mWidgets.empty()) {
    if ((theFlags->GetFlags() & WIDGETFLAGS_DRAW) != 0) {
      Draw(g);
    }
    return;
  }

  if ((theFlags->GetFlags() & WIDGETFLAGS_DRAW) != 0) {
    g->PushState();
    Draw(g);
    g->PopState();
  }

  auto anItr = mWidgets.begin();
  while (anItr != mWidgets.end()) {
    Widget *aWidget = *anItr;

    if (aWidget->mVisible) {
      if (aWidget == mWidgetManager->mBaseModalWidget) {
        theFlags->mIsOver = true;
      }

      Graphics aClipG(*g);
      aClipG.Translate(aWidget->mX, aWidget->mY);
      aWidget->DrawAll(theFlags, &aClipG);
      aWidget->mDirty = false;
    }

    ++anItr;
  }
}

void WidgetContainer::SysColorChanged() {
}

void WidgetContainer::SysColorChangedAll() {
  SysColorChanged();

  auto anItr = mWidgets.begin();
  while (anItr != mWidgets.end()) {
    Widget *aWidget = *anItr;

    aWidget->SysColorChangedAll();
    ++anItr;
  }
}

void WidgetContainer::DisableWidget(Widget *theWidget) {
}

void WidgetContainer::SetFocus(Widget *theWidget) {
}
