#include "UnicodeText.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <SDL3/SDL_stdinc.h>

#include "Image.hpp"
#include "Rect.hpp"
#include <cairo.h>
#include <fontconfig/fontconfig.h>
#include <glib-object.h>
#include <glib.h>
#include <glibconfig.h>
#include <pango/pango-attributes.h>
#include <pango/pango-font.h>
#include <pango/pango-fontmap.h>
#include <pango/pango-layout.h>
#include <pango/pango-types.h>
#include <pango/pangocairo.h>
#include <pango/pangofc-fontmap.h>

namespace Sexy {
namespace {

struct Unref {
  void operator()(void *theObject) const { g_object_unref(theObject); }
};

using FontMap = std::unique_ptr<PangoFontMap, Unref>;
using LayoutPtr = std::unique_ptr<PangoLayout, Unref>;
using FontDescription = std::unique_ptr<PangoFontDescription, decltype(&pango_font_description_free)>;

std::filesystem::path FindFontFile(std::string_view theFace) {
  namespace fs = std::filesystem;
  if (theFace.empty()) {
    return {};
  }
  const fs::path aName(std::u8string(theFace.begin(), theFace.end()));
  const fs::path aPackPath = fs::path("fonts") / aName;
  fs::path aTtfPath = aPackPath;
  aTtfPath += ".ttf";
  std::error_code anError;
  for (const auto &aPath : {aName, aPackPath, aTtfPath}) {
    if (fs::is_regular_file(aPath, anError)) {
      return aPath;
    }
  }

  // A loose font can also be referenced by its case-insensitive filename stem.
  const std::u8string aStem = aName.stem().u8string();
  for (fs::directory_iterator anEntry("fonts", anError), anEnd;
       !anError && anEntry != anEnd; anEntry.increment(anError)) {
    const auto anEntryStem = anEntry->path().stem().u8string();
    if (g_ascii_strcasecmp(reinterpret_cast<const char *>(anEntryStem.c_str()),
                           reinterpret_cast<const char *>(aStem.c_str())) == 0 &&
        anEntry->is_regular_file(anError)) {
      return anEntry->path();
    }
  }
  return {};
}

void AddFontDirectory(FcConfig *theConfig, const std::filesystem::path &theDirectory) {
  std::error_code anError;
  const auto aDirectory = std::filesystem::absolute(theDirectory, anError);
  if (!anError && std::filesystem::is_directory(aDirectory, anError)) {
    const auto aPath = aDirectory.u8string();
    FcConfigAppFontAddDir(theConfig, reinterpret_cast<const FcChar8 *>(aPath.c_str()));
  }
}

// Ask for pack families first, while leaving all other fonts available for missing glyphs.
std::string PackFontFamilies(FcConfig *theConfig) {
  std::string aFamilies;
  FcFontSet *aFonts = FcConfigGetFonts(theConfig, FcSetApplication);
  if (aFonts != nullptr) {
    for (int i = 0; i < aFonts->nfont; ++i) {
      FcChar8 *aFamily = nullptr;
      if (FcPatternGetString(aFonts->fonts[i], FC_FAMILY, 0, &aFamily) == FcResultMatch) {
        const std::string_view aName(reinterpret_cast<const char *>(aFamily));
        const std::string aFamilyEntry = std::string(aName) + ',';
        if (!aFamilies.starts_with(aFamilyEntry) && aFamilies.find(',' + aFamilyEntry) == std::string::npos) {
          aFamilies += aFamilyEntry;
        }
      }
    }
  }
  return aFamilies + "sans-serif";
}

FontMap MakeFontMap(std::string &theFamilies) {
  FontMap aMap(pango_cairo_font_map_new_for_font_type(CAIRO_FONT_TYPE_FT));
  if (!aMap) {
    return {};
  }

  // The Windows static build has no installed Fontconfig configuration.
#ifdef _WIN32
  FcConfig *aConfig = FcConfigCreate();
#else
  FcConfig *aConfig = FcInitLoadConfigAndFonts();
#endif
  if (aConfig == nullptr) {
    return aMap;
  }
  AddFontDirectory(aConfig, "fonts");
  theFamilies = PackFontFamilies(aConfig);
#ifdef _WIN32
  if (const char *aWindows = SDL_getenv("WINDIR")) {
    AddFontDirectory(aConfig, std::filesystem::u8path(aWindows) / "Fonts");
  }
  if (const char *aLocalAppData = SDL_getenv("LOCALAPPDATA")) {
    AddFontDirectory(aConfig, std::filesystem::u8path(aLocalAppData) / "Microsoft/Windows/Fonts");
  }
#endif
  pango_fc_font_map_set_config(PANGO_FC_FONT_MAP(aMap.get()), aConfig);
  FcConfigDestroy(aConfig);
  return aMap;
}

int PangoSize(int theSize) {
  return std::clamp(theSize, 0, G_MAXINT / PANGO_SCALE) * PANGO_SCALE;
}

void SetSpan(PangoAttrList *theAttrs, const UnicodeTextSpan &theSpan) {
  const auto anInsert = [&](PangoAttribute *theAttr) {
    theAttr->start_index = theSpan.mStart;
    theAttr->end_index = theSpan.mEnd;
    pango_attr_list_insert(theAttrs, theAttr);
  };
  anInsert(pango_attr_size_new_absolute(PangoSize(theSpan.mPixelSize)));
  const auto aChannel = [](int theValue) { return static_cast<guint16>(std::clamp(theValue, 0, 255) * 257); };
  const auto &aColor = theSpan.mColor;
  anInsert(pango_attr_foreground_new(aChannel(aColor.mRed), aChannel(aColor.mGreen), aChannel(aColor.mBlue)));
  // Pango treats zero as unset. One 16-bit alpha unit rounds to zero in Cairo's 8-bit bitmap.
  anInsert(pango_attr_foreground_alpha_new(std::max<guint16>(1, aChannel(aColor.mAlpha))));
}

std::unique_ptr<Image> Rasterize(SexyAppBase *theApp, PangoLayout *theLayout, const Rect &theInk) {
  constexpr int MAX_RASTER_PIXELS = 4 * 1024 * 1024;
  if (theInk.mWidth <= 0 || theInk.mHeight <= 0 || theInk.mWidth > MAX_RASTER_PIXELS / theInk.mHeight) {
    return {};
  }

  const std::unique_ptr<cairo_surface_t, decltype(&cairo_surface_destroy)> aSurface(
      cairo_image_surface_create(CAIRO_FORMAT_ARGB32, theInk.mWidth, theInk.mHeight), cairo_surface_destroy);
  if (cairo_surface_status(aSurface.get()) != CAIRO_STATUS_SUCCESS) {
    return {};
  }
  const std::unique_ptr<cairo_t, decltype(&cairo_destroy)> aContext(cairo_create(aSurface.get()), cairo_destroy);
  cairo_set_source_rgb(aContext.get(), 1.0, 1.0, 1.0);
  cairo_move_to(aContext.get(), -theInk.mX, -theInk.mY);
  pango_cairo_show_layout(aContext.get(), theLayout);
  cairo_surface_flush(aSurface.get());

  auto anImage = std::make_unique<Image>(theApp);
  anImage->Create(theInk.mWidth, theInk.mHeight);
  auto *aDest = anImage->GetBits();
  auto *aRow = cairo_image_surface_get_data(aSurface.get());
  const int aStride = cairo_image_surface_get_stride(aSurface.get());
  for (int y = 0; y < theInk.mHeight; ++y, aRow += aStride) {
    const auto *aPixels = reinterpret_cast<const uint32_t *>(aRow);
    for (int x = 0; x < theInk.mWidth; ++x) {
      const uint32_t aPixel = aPixels[x];
      const uint32_t anAlpha = aPixel >> 24;
      // Cairo stores premultiplied channels. The game renderer expects straight alpha.
      const auto aChannel = [&](int theShift) {
        return std::min(255u, ((aPixel >> theShift & 255u) * 255u + anAlpha / 2) / anAlpha);
      };
      *aDest++ = anAlpha == 0 ? 0 : (anAlpha << 24) | (aChannel(16) << 16) | (aChannel(8) << 8) | aChannel(0);
    }
  }
  anImage->BitsChanged();
  anImage->CommitBits();
  return anImage;
}

} // namespace

bool NeedsUnicodeShaping(uint32_t theChar) {
  if (theChar < 128) {
    return false;
  }
  switch (g_unichar_type(theChar)) {
  case G_UNICODE_SPACING_MARK:
  case G_UNICODE_ENCLOSING_MARK:
  case G_UNICODE_NON_SPACING_MARK:
  case G_UNICODE_FORMAT:
    return true;
  default:
    break;
  }
  switch (g_unichar_get_script(theChar)) {
  case G_UNICODE_SCRIPT_COMMON:
  case G_UNICODE_SCRIPT_LATIN:
  case G_UNICODE_SCRIPT_CYRILLIC:
  case G_UNICODE_SCRIPT_GREEK:
    return false;
  default:
    return true;
  }
}

struct UnicodeText::Data {
  struct Entry {
    std::string mText;
    UnicodeTextOptions mOptions;
    UnicodeTextLayout mLayout;
    std::unique_ptr<Image> mImage;
  };

  SexyAppBase *mApp;
  std::mutex mMutex;
  std::string mFamilies = "sans-serif";
  FontMap mMap;
  std::list<Entry> mCache;
  size_t mCachedPixels = 0;

  explicit Data(SexyAppBase *theApp) : mApp(theApp) {}

  PangoFontMap *GetFontMap() {
    if (!mMap) {
      mMap = MakeFontMap(mFamilies);
    }
    return mMap.get();
  }
};

UnicodeText::UnicodeText(SexyAppBase *theApp) : mData(std::make_unique<Data>(theApp)) {}
UnicodeText::~UnicodeText() = default;

std::string UnicodeText::DescribeFont(std::string_view theFace) {
  if (theFace.empty()) {
    return {};
  }
  auto &aData = *mData;
  const auto aLock = std::scoped_lock(aData.mMutex);
  FontDescription aFont(pango_font_description_new(), pango_font_description_free);
  const std::string aFace(theFace);
  pango_font_description_set_family(aFont.get(), aFace.c_str());

  const auto aPath = FindFontFile(theFace);
  if (!aPath.empty()) {
    std::error_code anError;
    const auto aFullPath = std::filesystem::absolute(aPath, anError).u8string();
    if (!anError) {
      const auto *aFilename = reinterpret_cast<const char *>(aFullPath.c_str());
      const std::unique_ptr<FcPattern, decltype(&FcPatternDestroy)> aPattern(
          FcFreeTypeQuery(reinterpret_cast<const FcChar8 *>(aFilename), 0, nullptr, nullptr), FcPatternDestroy);
      if (auto *aMap = aData.GetFontMap(); aMap && aPattern && pango_font_map_add_font_file(aMap, aFilename, nullptr)) {
        aFont.reset(pango_fc_font_description_from_pattern(aPattern.get(), false));
      }
    }
  }

  const std::unique_ptr<char, decltype(&g_free)> aDescription(pango_font_description_to_string(aFont.get()), g_free);
  return aDescription.get();
}

UnicodeTextLayout UnicodeText::Layout(std::string_view theText, const UnicodeTextOptions &theOptions, bool theDraw) {
  if (theText.empty() || theText.size() > G_MAXINT) {
    return {};
  }
  auto &aData = *mData;
  const auto aLock = std::scoped_lock(aData.mMutex);
  if (const auto anEntry = std::ranges::find_if(aData.mCache, [&](const auto &theEntry) {
        return theEntry.mText == theText && theEntry.mOptions == theOptions;
      });
      anEntry != aData.mCache.end()) {
    aData.mCache.splice(aData.mCache.begin(), aData.mCache, anEntry);
    return anEntry->mLayout;
  }

  auto *aMap = aData.GetFontMap();
  if (!aMap) {
    return {};
  }
  const std::unique_ptr<PangoContext, Unref> aContext(pango_font_map_create_context(aMap));
  const LayoutPtr aLayout(pango_layout_new(aContext.get()));
  const FontDescription aFont(pango_font_description_from_string(theOptions.mFontDescription.c_str()),
                              pango_font_description_free);
  const char *aFamily = pango_font_description_get_family(aFont.get());
  const std::string aFamilies = aFamily && *aFamily ? std::string(aFamily) + ',' + aData.mFamilies : aData.mFamilies;
  pango_font_description_set_family(aFont.get(), aFamilies.c_str());
  pango_font_description_set_absolute_size(aFont.get(), PangoSize(std::max(1, theOptions.mPixelSize)));
  if (theOptions.mBold) {
    pango_font_description_set_weight(aFont.get(), PANGO_WEIGHT_BOLD);
  }
  if (theOptions.mItalic) {
    pango_font_description_set_style(aFont.get(), PANGO_STYLE_ITALIC);
  }
  pango_layout_set_font_description(aLayout.get(), aFont.get());
  pango_layout_set_text(aLayout.get(), theText.data(), static_cast<int>(theText.size()));
  if (theOptions.mWrapWidth >= 0) {
    pango_layout_set_wrap(aLayout.get(), PANGO_WRAP_WORD_CHAR);
    pango_layout_set_width(aLayout.get(), PangoSize(theOptions.mWrapWidth));
    pango_layout_set_indent(aLayout.get(), PangoSize(theOptions.mIndent));
    pango_layout_set_spacing(aLayout.get(),
                             std::clamp(theOptions.mLineSpacing, G_MININT / PANGO_SCALE, G_MAXINT / PANGO_SCALE) *
                                 PANGO_SCALE);
    if (theOptions.mAlignment == TextAlignment::Center) {
      pango_layout_set_alignment(aLayout.get(), PANGO_ALIGN_CENTER);
    } else if (theOptions.mAlignment == TextAlignment::Right) {
      pango_layout_set_alignment(aLayout.get(), PANGO_ALIGN_RIGHT);
    }
  }

  const std::unique_ptr<PangoAttrList, decltype(&pango_attr_list_unref)> anAttrs(pango_attr_list_new(), pango_attr_list_unref);
  pango_attr_list_insert(anAttrs.get(), pango_attr_insert_hyphens_new(false));
  if (theOptions.mUnderline) {
    pango_attr_list_insert(anAttrs.get(), pango_attr_underline_new(PANGO_UNDERLINE_SINGLE));
  }
  for (const auto &aSpan : theOptions.mSpans) {
    SetSpan(anAttrs.get(), aSpan);
  }
  pango_layout_set_attributes(aLayout.get(), anAttrs.get());

  PangoRectangle anInk;
  PangoRectangle aLogical;
  pango_layout_get_pixel_extents(aLayout.get(), &anInk, &aLogical);
  UnicodeTextLayout aResult;
  aResult.mWidth = aLogical.width;
  aResult.mHeight = aLogical.height;
  aResult.mBaseline = PANGO_PIXELS(pango_layout_get_baseline(aLayout.get()));
  aResult.mLineCount = pango_layout_get_line_count(aLayout.get());
  aResult.mUnknownGlyphs = pango_layout_get_unknown_glyphs_count(aLayout.get());
  aResult.mInk = Rect(anInk.x, anInk.y, anInk.width, anInk.height);
  auto *aLastLine = pango_layout_get_line_readonly(aLayout.get(), aResult.mLineCount - 1);
  PangoRectangle aLastLineBounds;
  pango_layout_line_get_pixel_extents(aLastLine, nullptr, &aLastLineBounds);
  aResult.mLastLineWidth = aLastLineBounds.width;

  if (theDraw && aData.mApp) {
    auto anImage = Rasterize(aData.mApp, aLayout.get(), aResult.mInk);
    aResult.mImage = anImage.get();
    if (anImage) {
      aData.mCachedPixels += static_cast<size_t>(aResult.mInk.mWidth) * aResult.mInk.mHeight;
    }
    aData.mCache.push_front({std::string(theText), theOptions, aResult, std::move(anImage)});
  }
  return aResult;
}

void UnicodeText::TrimCache() {
  constexpr size_t MAX_CACHED_LAYOUTS = 128;
  constexpr size_t MAX_CACHED_PIXELS = 4 * 1024 * 1024;
  auto &aData = *mData;
  const auto aLock = std::scoped_lock(aData.mMutex);
  while (aData.mCache.size() > MAX_CACHED_LAYOUTS || aData.mCachedPixels > MAX_CACHED_PIXELS) {
    const auto &anEntry = aData.mCache.back();
    if (anEntry.mImage) {
      aData.mCachedPixels -= static_cast<size_t>(anEntry.mLayout.mInk.mWidth) * anEntry.mLayout.mInk.mHeight;
    }
    aData.mCache.pop_back();
  }
}

} // namespace Sexy
