#include "Objects/GameObject.hpp"

#include "Common/ObjectType.hpp"
#include "LawnApp.hpp"

using namespace Sexy;

GameObject::GameObject() : mApp(gLawnApp), mBoard(gLawnApp->mBoard) {
}

bool GameObject::BeginDraw(Graphics *g) const {
  if (!mVisible) {
    return false;
  }

  g->Translate(mX, mY);
  return true;
}

void GameObject::EndDraw(Graphics *g) const {
  g->Translate(-mX, -mY);
}

void GameObject::MakeParentGraphicsFrame(Graphics *g) const {
  g->Translate(-mX, -mY);
}

bool GameObject::IsOfClass(ClassId /*theClass*/) const {
  return false;
}
