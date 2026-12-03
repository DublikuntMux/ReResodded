#include "SharedImage.hpp"

#include <memory>
#include <utility>

#include "Image.hpp"
#include "SexyAppBase.hpp"

using namespace Sexy;

SharedImage::SharedImage() = default;
SharedImage::~SharedImage() = default;

SharedImageRef::SharedImageRef() = default;

SharedImageRef::SharedImageRef(const SharedImageRef &theSharedImageRef)
    : mSharedImage(theSharedImageRef.mSharedImage), mUnsharedImage(theSharedImageRef.mUnsharedImage) {

  if (mSharedImage != nullptr) {
    mSharedImage->mRefCount++;
  }
}

SharedImageRef::SharedImageRef(SharedImage *theSharedImage) : mSharedImage(theSharedImage) {

  if (theSharedImage != nullptr) {
    mSharedImage->mRefCount++;
  }
}

SharedImageRef::SharedImageRef(SharedImageRef &&theOther) noexcept
    : mSharedImage(std::exchange(theOther.mSharedImage, nullptr)),
      mUnsharedImage(std::exchange(theOther.mUnsharedImage, nullptr)),
      mOwnedImage(std::move(theOther.mOwnedImage)) {
}

SharedImageRef &SharedImageRef::operator=(SharedImageRef &&theOther) noexcept {
  if (this != &theOther) {
    Release();
    mSharedImage = std::exchange(theOther.mSharedImage, nullptr);
    mUnsharedImage = std::exchange(theOther.mUnsharedImage, nullptr);
    mOwnedImage = std::move(theOther.mOwnedImage);
  }
  return *this;
}

SharedImageRef::~SharedImageRef() {
  Release();
}

void SharedImageRef::Release() {
  mUnsharedImage = nullptr;
  mOwnedImage.reset();
  if ((mSharedImage != nullptr) && (--mSharedImage->mRefCount == 0 && gSexyAppBase != nullptr)) {
    gSexyAppBase->mCleanupSharedImages = true;
  }

  mSharedImage = nullptr;
}

SharedImageRef &SharedImageRef::operator=(const SharedImageRef &theSharedImageRef) {
  if (this == &theSharedImageRef) {
    return *this;
  }

  Release();
  mSharedImage = theSharedImageRef.mSharedImage;
  if (mSharedImage != nullptr) {
    mSharedImage->mRefCount++;
  }
  mUnsharedImage = theSharedImageRef.mUnsharedImage;
  return *this;
}

SharedImageRef &SharedImageRef::operator=(SharedImage *theSharedImage) {
  if (mSharedImage == theSharedImage && mUnsharedImage == nullptr) {
    return *this;
  }

  Release();
  mSharedImage = theSharedImage;
  if (mSharedImage != nullptr) {
    mSharedImage->mRefCount++;
  }
  return *this;
}

SharedImageRef &SharedImageRef::operator=(Image *theUnsharedImage) {
  if (mUnsharedImage == theUnsharedImage && mSharedImage == nullptr) {
    return *this;
  }

  Release();
  mUnsharedImage = theUnsharedImage;
  return *this;
}

SharedImageRef &SharedImageRef::operator=(std::unique_ptr<Image> theOwnedImage) {
  Release();
  mOwnedImage = std::move(theOwnedImage);
  mUnsharedImage = mOwnedImage.get();
  return *this;
}

Image *SharedImageRef::operator->() const {
  return Get();
}

SharedImageRef::operator Image *() const {
  return Get();
}

Image *SharedImageRef::Get() const {
  if (mUnsharedImage != nullptr) {
    return mUnsharedImage;
  }
  return mSharedImage != nullptr ? mSharedImage->mImage.get() : nullptr;
}
