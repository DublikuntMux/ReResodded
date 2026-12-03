#include "ImageDump.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <ctime>
#include <format>
#include <fstream>
#include <functional>
#include <map>
#include <ostream>
#include <set>
#include <span>
#include <string>

#include "Common.hpp"
#include "Image.hpp"
#include "Platform.hpp"
#include "Renderer.hpp"
#include <ImageLib.hpp>

using namespace Sexy;

namespace {

// The memory an image uses, in bytes.
struct ImageMemory {
  int mBits = 0;
  int mSurface = 0;
  int mTexture = 0;

  int GetTotal() const {
    return mBits + mSurface + mTexture;
  }

  ImageMemory &operator+=(const ImageMemory &theOther) {
    mBits += theOther.mBits;
    mSurface += theOther.mSurface;
    mTexture += theOther.mTexture;
    return *this;
  }
};

ImageMemory GetImageMemory(const Image &theImage) {
  const int aNumPixels = theImage.mWidth * theImage.mHeight;

  ImageMemory aMemory;
  if (!theImage.mBits.empty()) {
    aMemory.mBits = aNumPixels * 4;
  }
  if (theImage.mFBO != 0) {
    aMemory.mSurface = aNumPixels * 4; // Assume 32bit screen...
  }
  if (theImage.mGPUData != nullptr) {
    aMemory.mTexture = theImage.mGPUData->mTexMemSize;
  }
  return aMemory;
}

const char *GetPixelFormatName(PixelFormat theFormat) {
  switch (theFormat) {
  case PixelFormat::PIXEL_FORMAT_A8R8G8B8:
    return "A8R8G8B8";
  case PixelFormat::PIXEL_FORMAT_A4R4G4B4:
    return "A4R4G4B4";
  default:
    return "";
  }
}

std::string FormatMemoryCell(const std::string &theName, int theBytes) {
  return theBytes != 0 ? theName + "<BR>" + CommaSeperate(theBytes) : "&nbsp;";
}

void WriteTableCell(std::ostream &theStream, const std::string &theText) {
  theStream << "<TD>" << theText << "</TD>\n";
}

void WriteImageRow(std::ostream &theStream, Image &theImage, const std::string &theImageName, const std::string &theThumbName, int theThumbSize) {
  const ImageMemory aMemory = GetImageMemory(theImage);

  theStream << "<TR>\n";
  theStream << std::format("<TD><A HREF={}><IMG SRC={} WIDTH={} HEIGHT={}></A></TD>\n", theImageName, theThumbName, theThumbSize, theThumbSize);
  theStream << std::format("<TD ALIGN=RIGHT>{} x {}<BR>{} bytes</TD>\n", theImage.mWidth, theImage.mHeight, CommaSeperate(aMemory.GetTotal()));

  WriteTableCell(theStream, FormatMemoryCell("mBits", aMemory.mBits));
  WriteTableCell(theStream, FormatMemoryCell("Surface", aMemory.mSurface));
  if (theImage.mGPUData != nullptr) {
    WriteTableCell(theStream, std::format("Texture<BR>{}<BR>{}", GetPixelFormatName(theImage.mGPUData->mPixelFormat), CommaSeperate(aMemory.mTexture)));
  } else {
    WriteTableCell(theStream, "&nbsp;");
  }

  WriteTableCell(theStream, theImage.mHasAlpha ? "HasAlpha" : "&nbsp;");
  WriteTableCell(theStream, theImage.mHasTrans ? "HasTrans" : "&nbsp;");
  WriteTableCell(theStream, theImage.mFilePath.empty() ? "&nbsp;" : theImage.mFilePath);
  theStream << "</TR>\n";
}

void WriteTotalsRow(std::ostream &theStream, const ImageMemory &theTotal) {
  WriteTableCell(theStream, "Totals");
  WriteTableCell(theStream, CommaSeperate(theTotal.GetTotal()));
  WriteTableCell(theStream, CommaSeperate(theTotal.mBits));
  WriteTableCell(theStream, CommaSeperate(theTotal.mSurface));
  WriteTableCell(theStream, CommaSeperate(theTotal.mTexture));
  for (int i = 0; i < 2; i++) {
    WriteTableCell(theStream, "&nbsp;");
  }
  WriteTableCell(theStream, "&nbsp;");
}

template <size_t ThumbSize>
void FillThumbnail(Image &theImage, std::array<uint32_t, ThumbSize * ThumbSize> &theThumb) {
  const uint32_t *aBits = theImage.GetBits();
  if (aBits == nullptr || theImage.mWidth <= 0 || theImage.mHeight <= 0) {
    return;
  }

  for (int y = 0; y < static_cast<int>(ThumbSize); y++) {
    const int aSrcY = std::clamp(static_cast<int>(theImage.mHeight * (y + 0.5)) / static_cast<int>(ThumbSize), 0, theImage.mHeight - 1);
    for (int x = 0; x < static_cast<int>(ThumbSize); x++) {
      const int aSrcX = std::clamp(static_cast<int>(theImage.mWidth * (x + 0.5)) / static_cast<int>(ThumbSize), 0, theImage.mWidth - 1);
      theThumb[static_cast<size_t>(y) * ThumbSize + x] = aBits[aSrcX + (aSrcY * theImage.mWidth)];
    }
  }
}

} // namespace

void Sexy::DumpImages(const std::set<Image *> &theImages, const std::string &theFolder) {
  constexpr int THUMB_SIZE = 64;

  const std::string aDumpDir = theFolder + "/";
  Deltree(theFolder);
  MkDir(theFolder);

  std::multimap<int, Image *, std::greater<>> aSortedImages;
  ImageMemory aTotalMemory;
  for (Image *anImage : theImages) {
    const ImageMemory aMemory = GetImageMemory(*anImage);
    aTotalMemory += aMemory;
    aSortedImages.emplace(aMemory.GetTotal(), anImage);
  }

  std::ofstream aDumpStream(aDumpDir + "imagelist.html");
  const std::time_t aTime = std::time(nullptr);
  std::tm aLocalTime{};
  std::array<char, 64> aDate{};
  if (Platform::LocalTime(aTime, aLocalTime)) {
    std::strftime(aDate.data(), aDate.size(), "%c", &aLocalTime);
  }
  aDumpStream << "<HTML><BODY BGCOLOR=EEEEFF><CENTER><FONT SIZE=+2><B>" << aDate.data() << "</B></FONT><BR>\n";
  aDumpStream << "Total Image Allocation: " << CommaSeperate(aTotalMemory.GetTotal()) << " bytes<BR>";
  aDumpStream << "<TABLE BORDER=1 CELLSPACING=0 CELLPADDING=4>";

  std::array<uint32_t, THUMB_SIZE * THUMB_SIZE> aThumb{};

  int anImgNum = 0;
  for (const auto &[aMemorySize, anImage] : aSortedImages) {
    const std::string anImageName = std::format("img{:04}.png", anImgNum);
    const std::string aThumbName = std::format("thumb{:04}.jpg", anImgNum);
    anImgNum++;

    WriteImageRow(aDumpStream, *anImage, anImageName, aThumbName, THUMB_SIZE);

    Image aCopiedImage(*anImage);
    FillThumbnail<THUMB_SIZE>(aCopiedImage, aThumb);
    ImageLib::WriteImage(aDumpDir + aThumbName, {THUMB_SIZE, THUMB_SIZE, 3, aThumb}, ".jpeg");

    const int aWidth = aCopiedImage.GetWidth();
    const int aHeight = aCopiedImage.GetHeight();
    if (aWidth > 0 && aHeight > 0 && !aCopiedImage.mBits.empty()) {
      const size_t aSize = static_cast<size_t>(aWidth) * static_cast<size_t>(aHeight);
      const std::span<const uint32_t> aPixels(aCopiedImage.mBits.data(), aSize);
      ImageLib::WriteImage(aDumpDir + anImageName, {aWidth, aHeight, 3, aPixels}, ".png");
    }
  }

  WriteTotalsRow(aDumpStream, aTotalMemory);
  aDumpStream << "</TABLE></CENTER></BODY></HTML>" << '\n';
}
