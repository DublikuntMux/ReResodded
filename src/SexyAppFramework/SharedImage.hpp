#pragma once

#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <utility>

namespace Sexy {

class Image;

class SharedImage {
public:
  std::unique_ptr<Image> mImage;
  std::atomic<int> mRefCount = 0;

  SharedImage();
  ~SharedImage();
};

using SharedImageMap = std::map<std::pair<std::string, std::string>, SharedImage>;

class SharedImageRef {
public:
  SharedImage *mSharedImage = nullptr;
  Image *mUnsharedImage = nullptr;
  // Keeps mUnsharedImage alive if this reference was given the image itself; copies only refer to it.
  std::unique_ptr<Image> mOwnedImage;

  SharedImageRef();
  SharedImageRef(const SharedImageRef &theSharedImageRef);
  explicit SharedImageRef(SharedImage *theSharedImage);
  SharedImageRef(SharedImageRef &&theOther) noexcept;
  SharedImageRef &operator=(SharedImageRef &&theOther) noexcept;
  ~SharedImageRef();

  void Release();

  SharedImageRef &operator=(const SharedImageRef &theSharedImageRef);
  SharedImageRef &operator=(SharedImage *theSharedImage);
  SharedImageRef &operator=(Image *theUnsharedImage);
  SharedImageRef &operator=(std::unique_ptr<Image> theOwnedImage);
  Image *Get() const;
  Image *operator->() const;
  explicit operator Image *() const;
};

} // namespace Sexy
