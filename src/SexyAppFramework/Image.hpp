#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include <glm/fwd.hpp>

#include "Color.hpp"
#include "Rect.hpp"
#include "RenderingTypes.hpp"
#include "TriVertex.hpp"

namespace Sexy {

enum class AnimType : int {
  ANIM_TYPE_NONE,
  ANIM_TYPE_ONCE,
  ANIM_TYPE_PING_PONG,
  ANIM_TYPE_LOOP,
};

struct AnimInfo {
  AnimType mAnimType = AnimType::ANIM_TYPE_NONE;
  int mFrameDelay = 1; // 1/100s
  int mNumCels = 1;
  std::vector<int> mPerFrameDelay;
  std::vector<int> mFrameMap;
  int mTotalAnimTime = 0;

  void SetPerFrameDelay(int theFrame, int theTime);
  void Compute(int theNumCels, int theBeginFrameTime = 0, int theEndFrameTime = 0);

  int GetPerFrameCel(int theTime);
  int GetCel(int theTime);
};

class SexyAppBase;
class TextureData;

const uint32_t MEMORYCHECK_ID = 0x4BEEFADE;

// An image whose pixels are in memory, with a texture that is made from them. The pixels of an image from a file are freed
// when there is a texture. Once something is drawn on an image, its pixels are in a texture and only brought into memory
// when needed.
class Image {
public:
  std::string mFilePath;
  int mWidth = 0;
  int mHeight = 0;

  // for image strips
  int mNumRows = 1;
  int mNumCols = 1;

  // for animations
  std::unique_ptr<AnimInfo> mAnimInfo;

  mutable std::vector<uint32_t> mBits;
  int mBitsChangedCount = 0;
  int mFileBitsChangedCount = -1; // what mBitsChangedCount was when the pixels were those of the image's file
  std::unique_ptr<TextureData> mGPUData;
  uint32_t mGPUFlags = 0; // see ImageFlags

  bool mHasTrans = false;
  bool mHasAlpha = false;

  bool mBitsChanged = false;
  SexyAppBase *mApp;

  // Only used once something has been drawn on the image
  TextureHandle mTexID = NO_TEXTURE;
  uint32_t mFBO = 0;

  Image();
  explicit Image(SexyAppBase *theApp);
  Image(const Image &theImage);
  Image &operator=(const Image &) = delete;
  Image(Image &&) = delete;
  Image &operator=(Image &&) = delete;
  ~Image();

  int GetWidth() const;
  int GetHeight() const;
  int GetCelWidth() const;           // returns the width of just 1 cel in a strip of images
  int GetCelHeight() const;          // like above but for vertical strips
  int GetAnimCel(int theTime) const; // use animinfo to return appropriate cel to draw at the time
  Rect GetAnimCelRect(int theTime) const;
  Rect GetCelRect(int theCel) const;             // Gets the rectangle for the given cel at the specified row/col
  Rect GetCelRect(int theCol, int theRow) const; // Same as above, but for an image with both multiple rows and cols
  void CopyAttributes(Image *theFrom);

  void BitsChanged();
  // Finds out if any pixels are transparent.
  void CommitBits();

  void SetBits(uint32_t *theBits, int theWidth, int theHeight, bool theCommitBits = true);
  void Create(int theWidth, int theHeight);
  // Loads the pixels again if they aren't in memory.
  uint32_t *GetBits();
  const uint32_t *GetBits() const;
  // Frees the memory of the pixels if they can be loaded again.
  void ReleaseBits();
  // Whether the pixels are those of the image's file
  bool IsAsInFile() const;

  // Copies the pixels of another image that aren't transparent.
  void CopyPixels(Image &theSource, int theX, int theY);

  // The texture of the image, for code that uses OpenGL directly.
  TextureHandle GetTexture();
  // Makes the texture and framebuffer to draw on.
  void MakeRenderTarget();
  // Deletes them. The pixels are lost if they are not in memory.
  void DeleteRenderTarget();

  void FillRect(const Rect &theRect, const Color &theColor, int theDrawMode);
  void DrawRect(const Rect &theRect, const Color &theColor, int theDrawMode);
  void DrawLine(
      double theStartX, double theStartY, double theEndX, double theEndY, const Color &theColor, int theDrawMode);
  void Blt(
      Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode);
  void BltF(Image *theImage,
            float theX,
            float theY,
            const Rect &theSrcRect,
            const Rect &theClipRect,
            const Color &theColor,
            int theDrawMode);
  void BltRotated(Image *theImage,
                  float theX,
                  float theY,
                  const Rect &theSrcRect,
                  const Rect &theClipRect,
                  const Color &theColor,
                  int theDrawMode,
                  double theRot,
                  float theRotCenterX,
                  float theRotCenterY);
  void StretchBlt(Image *theImage,
                  const Rect &theDestRect,
                  const Rect &theSrcRect,
                  const Rect &theClipRect,
                  const Color &theColor,
                  int theDrawMode);
  void BltMatrix(Image *theImage,
                 float x,
                 float y,
                 const glm::mat3 &theMatrix,
                 const Rect &theClipRect,
                 const Color &theColor,
                 int theDrawMode,
                 const Rect &theSrcRect);
  // Draws theSrcRect of theImage on a quad whose corners are its top left, top right, bottom right and bottom left.
  void BltQuad(Image *theImage,
               std::span<const glm::vec2, 4> theCorners,
               const Rect &theSrcRect,
               const Color &theColor,
               int theDrawMode);
  void BltTrianglesTex(Image *theTexture,
                       std::span<const TriVertexTriangle> theTriangles,
                       const Rect &theClipRect,
                       const Color &theColor,
                       int theDrawMode,
                       float tx,
                       float ty);
  void BltRawTexture(TextureHandle theTexture,
                     int theTexWidth,
                     int theTexHeight,
                     const Rect &theDestRect,
                     const Rect &theSrcRect,
                     const Rect &theClipRect,
                     const Color &theColor,
                     int theDrawMode);
  void BltMirror(
      Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode);
  void StretchBltMirror(Image *theImage,
                        const Rect &theDestRect,
                        const Rect &theSrcRect,
                        const Rect &theClipRect,
                        const Color &theColor,
                        int theDrawMode);

private:
  void ReadBits() const;
};

} // namespace Sexy
