#pragma once

#include <span>
#include <string>
#include <vector>

#include <glm/fwd.hpp>

#include "Color.hpp"
#include "Image.hpp"
#include "Rect.hpp"
#include "TriVertex.hpp"

namespace Sexy {

class Font;
class Transform;

class Graphics;

class GraphicsState {
public:
  Image *mDestImage = nullptr; // may be null to only measure text
  float mTransX = 0.0f;
  float mTransY = 0.0f;
  float mScaleX = 0.0f;
  float mScaleY = 0.0f;
  float mScaleOrigX = 0.0f;
  float mScaleOrigY = 0.0f;
  Rect mClipRect;
  Color mColor;
  Font *mFont = nullptr;
  int mDrawMode = 0;
  bool mColorizeImages = false;
  bool mWriteColoredString = false;

  void CopyStateFrom(const GraphicsState *theState);
};

using GraphicsStateList = std::vector<GraphicsState>;

class Graphics : public GraphicsState {
public:
  static constexpr int DRAWMODE_NORMAL = 0;
  static constexpr int DRAWMODE_ADDITIVE = 1;
  static constexpr int DRAWMODE_MULTIPLY = 2;

  GraphicsStateList mStateStack;

protected:
  void DrawImageTransformHelper(
      Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y, bool theUseFloat);

public:
  Graphics(const Graphics &theGraphics);
  Graphics &operator=(const Graphics &) = default;
  Graphics(Graphics &&) noexcept = default;
  Graphics &operator=(Graphics &&) noexcept = default;
  explicit Graphics(Image *theDestImage = nullptr);
  virtual ~Graphics() = default;

  void PushState();
  void PopState();

  void SetFont(Font *theFont);
  Font *GetFont();

  void SetColor(const Color &theColor);
  const Color &GetColor();

  void SetDrawMode(int theDrawMode);
  int GetDrawMode();

  void SetColorizeImages(bool theColorizeImages);
  bool GetColorizeImages();

  void FillRect(int theX, int theY, int theWidth, int theHeight);
  void FillRect(const Rect &theRect);
  void DrawRect(int theX, int theY, int theWidth, int theHeight);
  void DrawRect(const Rect &theRect);
  void DrawString(const std::string &theString, int theX, int theY);

private:
  bool DrawLineClipHelper(double *theStartX, double *theStartY, double *theEndX, double *theEndY);

public:
  void DrawLine(int theStartX, int theStartY, int theEndX, int theEndY);

  void DrawImage(Image *theImage, int theX, int theY);
  void DrawImage(Image *theImage, int theX, int theY, const Rect &theSrcRect);
  void DrawImage(Image *theImage, const Rect &theDestRect, const Rect &theSrcRect);
  void DrawImage(Image *theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight);
  void DrawImageF(Image *theImage, float theX, float theY);
  void DrawImageF(Image *theImage, float theX, float theY, const Rect &theSrcRect);

  void DrawImageMirror(Image *theImage, int theX, int theY, bool theMirror = true);
  void DrawImageMirror(Image *theImage, int theX, int theY, const Rect &theSrcRect, bool theMirror = true);
  void DrawImageMirror(Image *theImage, const Rect &theDestRect, const Rect &theSrcRect, bool theMirror = true);

  void DrawImageRotated(Image *theImage, int theX, int theY, double theRot, const Rect *theSrcRect = nullptr);
  void DrawImageRotated(Image *theImage,
                        int theX,
                        int theY,
                        double theRot,
                        int theRotCenterX,
                        int theRotCenterY,
                        const Rect *theSrcRect = nullptr);
  void DrawImageRotatedF(Image *theImage, float theX, float theY, double theRot, const Rect *theSrcRect = nullptr);
  void DrawImageRotatedF(Image *theImage,
                         float theX,
                         float theY,
                         double theRot,
                         float theRotCenterX,
                         float theRotCenterY,
                         const Rect *theSrcRect = nullptr);

  void DrawImageMatrix(Image *theImage, const glm::mat3 &theMatrix, float x = 0, float y = 0);
  void DrawImageMatrix(
      Image *theImage, const glm::mat3 &theMatrix, const Rect &theSrcRect, float x = 0, float y = 0);
  void DrawImageTransform(Image *theImage, const Transform &theTransform, float x = 0, float y = 0);
  void DrawImageTransform(
      Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x = 0, float y = 0);
  void DrawImageTransformF(Image *theImage, const Transform &theTransform, float x = 0, float y = 0);
  void DrawImageTransformF(
      Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x = 0, float y = 0);
  void DrawTriangleTex(Image *theTexture, const TriVertex &v1, const TriVertex &v2, const TriVertex &v3);
  void DrawTrianglesTex(Image *theTexture, std::span<const TriVertexTriangle> theTriangles);

  void DrawImageCel(Image *theImageStrip, int theX, int theY, int theCel);
  void DrawImageCel(Image *theImageStrip, const Rect &theDestRect, int theCel);
  void DrawImageCel(Image *theImageStrip, int theX, int theY, int theCelCol, int theCelRow);
  void DrawImageCel(Image *theImageStrip, const Rect &theDestRect, int theCelCol, int theCelRow);

  void DrawImageAnim(Image *theImageAnim, int theX, int theY, int theTime);

  void ClearClipRect();
  void SetClipRect(int theX, int theY, int theWidth, int theHeight);
  void SetClipRect(const Rect &theRect);
  void ClipRect(int theX, int theY, int theWidth, int theHeight);
  void ClipRect(const Rect &theRect);
  void Translate(int theTransX, int theTransY);
  void TranslateF(float theTransX, float theTransY);

  // In progress: Only affects DrawImage
  void SetScale(float theScaleX, float theScaleY, float theOrigX, float theOrigY);

  int StringWidth(const std::string &theString);
  void DrawImageBox(const Rect &theDest, Image *theComponentImage);
  void DrawImageBox(const Rect &theSrc, const Rect &theDest, Image *theComponentImage);

  int WriteString(const std::string &theString,
                  int theX,
                  int theY,
                  int theWidth = -1,
                  int theJustification = 0,
                  bool theDrawString = true,
                  int theOffset = 0,
                  int theLength = -1,
                  int theOldColor = -1);
  int WriteWordWrapped(const Rect &theRect,
                       const std::string &theLine,
                       int theLineSpacing = -1,
                       int theJustification = -1,
                       int *theMaxWidth = nullptr,
                       int theMaxChars = -1,
                       int *theLastWidth = nullptr);
  int DrawStringColor(const std::string &theLine,
                      int theX,
                      int theY,
                      int theOldColor = -1); // works like DrawString but can have color tags like ^ff0000^.
  int DrawStringWordWrapped(const std::string &theLine,
                            int theX,
                            int theY,
                            int theWrapWidth = 10000000,
                            int theLineSpacing = -1,
                            int theJustification = -1,
                            int *theMaxWidth = nullptr); // works like DrawString but also word wraps
  int GetWordWrappedHeight(int theWidth, const std::string &theLine, int theLineSpacing = -1, int *theMaxWidth = nullptr);
};

class GraphicsAutoState {
public:
  Graphics *mG;

  explicit GraphicsAutoState(Graphics *theG) : mG(theG) {
    mG->PushState();
  }

  ~GraphicsAutoState() {
    mG->PopState();
  }
  GraphicsAutoState(const GraphicsAutoState &) = delete;
  GraphicsAutoState &operator=(const GraphicsAutoState &) = delete;
};

} // namespace Sexy
