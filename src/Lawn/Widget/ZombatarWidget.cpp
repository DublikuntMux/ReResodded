#include "Widget/ZombatarWidget.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <memory>
#include <span>
#include <utility>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "ImageLib.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/GameSelector.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

namespace {
class PortraitItem {
public:
  Sexy::Image **mLine;
  Sexy::Image **mColor;
  bool mAllowColor;
  int mOffsetX;
  int mOffsetY;
  int mColorOffsetX;
  int mColorOffsetY;
};

constexpr Sexy::EnumArray<PortraitItem, ZombatarItem::NUM_ZOMBATAR_ITEMS> PORTRAIT_ITEMS = {
    {
        {
            {&IMAGE_ZOMBATAR_CLOTHES_1, nullptr, false, 49, 69, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_2, nullptr, false, 37, 59, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_3, nullptr, false, 48, 70, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_4, nullptr, false, 38, 70, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_5, nullptr, false, 52, 74, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_6, nullptr, false, 54, 69, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_7, nullptr, false, 39, 64, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_8, nullptr, false, 50, 69, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_9, nullptr, false, 51, 61, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_10, nullptr, false, 46, 68, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_11, nullptr, false, 46, 70, 0, 0},
            {&IMAGE_ZOMBATAR_CLOTHES_12, nullptr, false, 41, 73, 0, 0},

            {&IMAGE_ZOMBATAR_HATS_1, &IMAGE_ZOMBATAR_HATS_1_MASK, true, -10, -35, -2, -1},
            {&IMAGE_ZOMBATAR_HATS_2, nullptr, true, 9, -28, 0, 0},
            {&IMAGE_ZOMBATAR_HATS_3, &IMAGE_ZOMBATAR_HATS_3_MASK, true, 15, -20, -15, 1},
            {&IMAGE_ZOMBATAR_HATS_4, nullptr, true, -27, -30, 0, 0},
            {&IMAGE_ZOMBATAR_HATS_5, nullptr, true, 3, -24, 0, 0},
            {&IMAGE_ZOMBATAR_HATS_6, &IMAGE_ZOMBATAR_HATS_6_MASK, true, -20, -37, -4, 2},
            {&IMAGE_ZOMBATAR_HATS_7, &IMAGE_ZOMBATAR_HATS_7_MASK, true, 15, -23, 1, -15},
            {&IMAGE_ZOMBATAR_HATS_8, &IMAGE_ZOMBATAR_HATS_8_MASK, true, -35, -40, 2, 2},
            {&IMAGE_ZOMBATAR_HATS_9, &IMAGE_ZOMBATAR_HATS_9_MASK, true, 0, -40, 2, 2},
            {&IMAGE_ZOMBATAR_HATS_10, nullptr, true, -25, 5, 0, 0},
            {&IMAGE_ZOMBATAR_HATS_11, &IMAGE_ZOMBATAR_HATS_11_MASK, true, 25, -18, -1, -14},
            {&IMAGE_ZOMBATAR_HATS_12, nullptr, true, 5, -25, 0, 0},
            {&IMAGE_ZOMBATAR_HATS_13, nullptr, false, -20, -40, 0, 0},
            {&IMAGE_ZOMBATAR_HATS_14, nullptr, true, -15, -35, 0, 0},

            {&IMAGE_ZOMBATAR_HAIR_1, &IMAGE_ZOMBATAR_HAIR_1_MASK, true, -5, -40, -9, -2},
            {&IMAGE_ZOMBATAR_HAIR_2, &IMAGE_ZOMBATAR_HAIR_2_MASK, true, -15, -15, -2, -4},
            {&IMAGE_ZOMBATAR_HAIR_3, nullptr, false, -15, -10, 0, 0},
            {&IMAGE_ZOMBATAR_HAIR_4, nullptr, true, -8, -25, 0, 0},
            {&IMAGE_ZOMBATAR_HAIR_5, nullptr, true, -2, -3, 0, 0},
            {&IMAGE_ZOMBATAR_HAIR_6, nullptr, true, 1, -27, 3, 2},
            {&IMAGE_ZOMBATAR_HAIR_7, nullptr, true, 13, -18, 0, 0},
            {&IMAGE_ZOMBATAR_HAIR_8, nullptr, true, -10, -25, 0, 0},
            {&IMAGE_ZOMBATAR_HAIR_9, nullptr, true, 90, 15, 0, 0},
            {&IMAGE_ZOMBATAR_HAIR_10, nullptr, true, -15, -8, 0, 0},
            {&IMAGE_ZOMBATAR_HAIR_11, &IMAGE_ZOMBATAR_HAIR_11_MASK, true, -5, -21, -3, -3},
            {&IMAGE_ZOMBATAR_HAIR_12, &IMAGE_ZOMBATAR_HAIR_12_MASK, true, 18, -42, -2, -4},
            {&IMAGE_ZOMBATAR_HAIR_13, &IMAGE_ZOMBATAR_HAIR_13_MASK, true, -5, -27, -3, -2},
            {&IMAGE_ZOMBATAR_HAIR_14, &IMAGE_ZOMBATAR_HAIR_14_MASK, true, -29, -42, -1, -5},
            {&IMAGE_ZOMBATAR_HAIR_15, &IMAGE_ZOMBATAR_HAIR_15_MASK, true, 7, -36, 0, 0},
            {&IMAGE_ZOMBATAR_HAIR_16, nullptr, true, -12, -20, 0, 0},

            {&IMAGE_ZOMBATAR_EYEWEAR_1, &IMAGE_ZOMBATAR_EYEWEAR_1_MASK, true, -9, 33, 1, 0},
            {&IMAGE_ZOMBATAR_EYEWEAR_2, &IMAGE_ZOMBATAR_EYEWEAR_2_MASK, true, -6, 46, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_3, &IMAGE_ZOMBATAR_EYEWEAR_3_MASK, true, -9, 29, 1, 0},
            {&IMAGE_ZOMBATAR_EYEWEAR_4, &IMAGE_ZOMBATAR_EYEWEAR_4_MASK, true, -9, 39, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_5, &IMAGE_ZOMBATAR_EYEWEAR_5_MASK, true, -7, 36, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_6, &IMAGE_ZOMBATAR_EYEWEAR_6_MASK, true, -8, 39, 0, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_7, &IMAGE_ZOMBATAR_EYEWEAR_7_MASK, true, 13, 51, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_8, &IMAGE_ZOMBATAR_EYEWEAR_8_MASK, true, -5, 31, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_9, &IMAGE_ZOMBATAR_EYEWEAR_9_MASK, true, -1, 61, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_10, &IMAGE_ZOMBATAR_EYEWEAR_10_MASK, true, -6, 36, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_11, &IMAGE_ZOMBATAR_EYEWEAR_11_MASK, true, -6, 28, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_12, &IMAGE_ZOMBATAR_EYEWEAR_12_MASK, false, 0, 56, 1, 1},
            {&IMAGE_ZOMBATAR_EYEWEAR_13, nullptr, false, -8, 41, 0, 0},
            {&IMAGE_ZOMBATAR_EYEWEAR_14, nullptr, false, -3, 24, 0, 0},
            {&IMAGE_ZOMBATAR_EYEWEAR_15, nullptr, false, 4, 25, 0, 0},
            {&IMAGE_ZOMBATAR_EYEWEAR_16, nullptr, false, -3, 25, 0, 0},

            {&IMAGE_ZOMBATAR_FACIALHAIR_1, &IMAGE_ZOMBATAR_FACIALHAIR_1_MASK, true, -3, 67, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_2, nullptr, true, 13, 70, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_3, nullptr, true, 7, 70, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_4, &IMAGE_ZOMBATAR_FACIALHAIR_4_MASK, true, 0, 65, -3, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_5, nullptr, true, 31, 105, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_6, nullptr, true, 10, 72, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_7, nullptr, true, -25, 67, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_8, &IMAGE_ZOMBATAR_FACIALHAIR_8_MASK, true, 7, 65, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_9, &IMAGE_ZOMBATAR_FACIALHAIR_9_MASK, true, 3, 65, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_10, &IMAGE_ZOMBATAR_FACIALHAIR_10_MASK, true, 6, 72, 0, -2},
            {&IMAGE_ZOMBATAR_FACIALHAIR_11, &IMAGE_ZOMBATAR_FACIALHAIR_11_MASK, true, 6, 52, -1, -3},
            {&IMAGE_ZOMBATAR_FACIALHAIR_12, &IMAGE_ZOMBATAR_FACIALHAIR_12_MASK, true, -2, 66, -7, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_13, nullptr, true, 7, 70, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_14, &IMAGE_ZOMBATAR_FACIALHAIR_14_MASK, true, -20, 63, -1, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_15, &IMAGE_ZOMBATAR_FACIALHAIR_15_MASK, true, 25, 105, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_16, &IMAGE_ZOMBATAR_FACIALHAIR_16_MASK, true, 25, 100, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_17, nullptr, true, 5, 70, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_18, &IMAGE_ZOMBATAR_FACIALHAIR_18_MASK, true, 20, 56, 0, -4},
            {&IMAGE_ZOMBATAR_FACIALHAIR_19, nullptr, true, 8, 52, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_20, nullptr, true, 76, 40, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_21, &IMAGE_ZOMBATAR_FACIALHAIR_21_MASK, true, 80, 43, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_22, &IMAGE_ZOMBATAR_FACIALHAIR_22_MASK, true, -22, 51, -3, -5},
            {&IMAGE_ZOMBATAR_FACIALHAIR_23, &IMAGE_ZOMBATAR_FACIALHAIR_23_MASK, true, 20, 105, 0, 0},
            {&IMAGE_ZOMBATAR_FACIALHAIR_24, &IMAGE_ZOMBATAR_FACIALHAIR_24_MASK, true, 0, 68, -1, 0},

            {&IMAGE_ZOMBATAR_TIDBITS_1, nullptr, true, -9, 24, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_2, nullptr, true, -9, 24, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_3, nullptr, true, 9, 72, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_4, nullptr, false, -6, 23, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_5, nullptr, false, -6, 19, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_6, nullptr, false, -9, 27, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_7, nullptr, false, -9, 33, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_8, nullptr, false, -4, 16, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_9, nullptr, false, -16, 37, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_10, nullptr, true, -1, 32, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_11, nullptr, true, -1, 31, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_12, nullptr, true, 49, 52, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_13, nullptr, false, 51, 11, 0, 0},
            {&IMAGE_ZOMBATAR_TIDBITS_14, nullptr, false, 76, 76, 0, 0},

            {&IMAGE_ZOMBATAR_ACCESSORY_1, nullptr, false, 65, 70, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_2, nullptr, false, 70, 70, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_3, nullptr, false, 48, 73, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_4, nullptr, false, 93, 55, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_5, nullptr, false, 93, 60, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_6, nullptr, false, 93, 60, 0, 0},

            {&IMAGE_ZOMBATAR_ACCESSORY_8, nullptr, false, 66, 71, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_9, nullptr, false, 80, 25, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_10, nullptr, true, 23, 78, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_11, nullptr, false, 5, 60, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_12, nullptr, true, 97, 52, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_13, nullptr, false, 40, 90, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_14, nullptr, true, 30, 105, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_15, nullptr, true, 95, 30, 0, 0},
            {&IMAGE_ZOMBATAR_ACCESSORY_16, nullptr, false, -25, 0, 0, 0},

            {&IMAGE_ZOMBATAR_BACKGROUND_CRAZYDAVE, nullptr, false, 0, 0, 0, 0},
            {&IMAGE_ZOMBATAR_BACKGROUND_MENU, nullptr, false, 0, 0, 0, 0},
            {&IMAGE_ZOMBATAR_BACKGROUND_MENU_DOS, nullptr, false, 0, 0, 0, 0},
            {&IMAGE_ZOMBATAR_BACKGROUND_ROOF, nullptr, false, 0, 0, 0, 0},
            {&IMAGE_ZOMBATAR_BACKGROUND_BLANK, nullptr, true, 0, 0, 0, 0},
        },
    },
};
} // namespace

constexpr std::array<Color, 12> SKIN_COLORS = {
    Color(134, 147, 122),
    Color(79, 135, 94),
    Color(127, 135, 94),
    Color(120, 130, 50),
    Color(156, 163, 105),
    Color(96, 151, 11),
    Color(147, 184, 77),
    Color(82, 143, 54),
    Color(121, 168, 99),
    Color(65, 156, 74),
    Color(107, 178, 114),
    Color(104, 121, 90),
};
constexpr std::array<Color, 18> MORE_COLORS = {
    Color(151, 33, 33),
    Color(199, 53, 53),
    Color(220, 112, 47),
    Color(251, 251, 172),
    Color(240, 210, 87),
    Color(165, 126, 65),
    Color(106, 72, 32),
    Color(72, 35, 5),
    Color(50, 56, 61),
    Color(0, 0, 0),
    Color(197, 239, 239),
    Color(63, 109, 242),
    Color(13, 202, 151),
    Color(158, 183, 19),
    Color(30, 210, 64),
    Color(225, 65, 230),
    Color(128, 47, 204),
    Color(255, 255, 255),
};

static const int TIME_TRANSITION_END = 100;
static constexpr int WIDGET_X = 25;
static constexpr int WIDGET_Y = 25;

namespace {

// Where an item of the wardrobe grid is drawn inside its slot
struct ThumbnailLayout {
  float mScaleX = 0.27f;
  float mScaleY = 0.27f;
  int mOffsetX = 0;
  int mOffsetY = 0;
};

// Positions and scales recreated by @InLiothixi for Stable Decompile
constexpr Sexy::EnumArray<ThumbnailLayout, ZombatarItem::NUM_ZOMBATAR_ITEMS> THUMBNAIL_LAYOUTS = {
    {
        {
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 12, .mOffsetY = 33}, // CLOTHES_1
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = -3, .mOffsetY = 20}, // CLOTHES_2
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 12, .mOffsetY = 33}, // CLOTHES_3
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetY = 33},                 // CLOTHES_4
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 12, .mOffsetY = 33}, // CLOTHES_5
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 12, .mOffsetY = 33}, // CLOTHES_6
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetY = 27},                 // CLOTHES_7
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 12, .mOffsetY = 33}, // CLOTHES_8
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 13, .mOffsetY = 22}, // CLOTHES_9
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 12, .mOffsetY = 29}, // CLOTHES_10
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 12, .mOffsetY = 33}, // CLOTHES_11
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 6, .mOffsetY = 33},  // CLOTHES_12

            {.mScaleX = 0.375f, .mScaleY = 0.375f, .mOffsetX = -2, .mOffsetY = -1}, // HATS_1
            {.mScaleX = 0.375f, .mScaleY = 0.375f},                                 // HATS_2
            {.mScaleX = 0.465f, .mScaleY = 0.465f, .mOffsetX = 10, .mOffsetY = 7},  // HATS_3
            {.mScaleX = 0.375f, .mScaleY = 0.375f},                                 // HATS_4
            {.mScaleX = 0.44f, .mScaleY = 0.44f},                                   // HATS_5
            {.mScaleX = 0.3f, .mScaleY = 0.3f, .mOffsetX = -4, .mOffsetY = 2},      // HATS_6
            // 56.5% was tuned to fit the hat thumbnail.
            // NOLINTNEXTLINE(modernize-use-std-numbers)
            {.mScaleX = 0.565f, .mScaleY = 0.565f, .mOffsetX = 1, .mOffsetY = 25},  // HATS_7
            {.mScaleX = 0.275f, .mScaleY = 0.275f, .mOffsetX = 2, .mOffsetY = 2},   // HATS_8
            {.mScaleX = 0.43f, .mScaleY = 0.43f, .mOffsetX = 2, .mOffsetY = 2},     // HATS_9
            {.mScaleX = 0.35f, .mScaleY = 0.35f, .mOffsetX = -1, .mOffsetY = 15},   // HATS_10
            {.mScaleX = 0.455f, .mScaleY = 0.35f, .mOffsetX = -1, .mOffsetY = -10}, // HATS_11
            {.mScaleX = 0.39f, .mScaleY = 0.39f},                                   // HATS_12
            {.mScaleX = 0.3025f, .mScaleY = 0.3025f},                               // HATS_13
            {.mScaleX = 0.345f, .mScaleY = 0.345f},                                 // HATS_14

            {.mScaleX = 0.35f, .mScaleY = 0.35f, .mOffsetX = -9, .mOffsetY = -2},     // HAIR_1
            {.mScaleX = 0.325f, .mScaleY = 0.325f, .mOffsetX = -2, .mOffsetY = -4},   // HAIR_2
            {.mScaleX = 0.35f, .mScaleY = 0.35f},                                     // HAIR_3
            {.mScaleX = 0.325f, .mScaleY = 0.325f},                                   // HAIR_4
            {.mScaleX = 0.4f, .mScaleY = 0.4f},                                       // HAIR_5
            {.mScaleX = 0.425f, .mScaleY = 0.425f},                                   // HAIR_6
            {.mScaleX = 0.5f, .mScaleY = 0.5f},                                       // HAIR_7
            {.mScaleX = 0.35f, .mScaleY = 0.35f},                                     // HAIR_8
            {.mScaleX = 1.4f, .mScaleY = 0.9f},                                       // HAIR_9
            {.mScaleX = 0.3f, .mScaleY = 0.3f},                                       // HAIR_10
            {.mScaleX = 0.375f, .mScaleY = 0.375f, .mOffsetX = -3, .mOffsetY = -3},   // HAIR_11
            {.mScaleX = 0.35f, .mScaleY = 0.35f, .mOffsetX = -2, .mOffsetY = -4},     // HAIR_12
            {.mScaleX = 0.35f, .mScaleY = 0.35f, .mOffsetX = -3, .mOffsetY = -2},     // HAIR_13
            {.mScaleX = 0.2875f, .mScaleY = 0.2875f, .mOffsetX = -3, .mOffsetY = -6}, // HAIR_14
            {.mScaleX = 0.35f, .mScaleY = 0.35f},                                     // HAIR_15
            {.mScaleX = 0.35f, .mScaleY = 0.35f},                                     // HAIR_16

            {.mScaleX = 0.39f, .mScaleY = 0.39f, .mOffsetX = 1},                    // EYEWEAR_1
            {.mScaleX = 0.4125f, .mScaleY = 0.39f, .mOffsetX = 1, .mOffsetY = 1},   // EYEWEAR_2
            {.mScaleX = 0.4f, .mScaleY = 0.39f, .mOffsetX = 1},                     // EYEWEAR_3
            {.mScaleX = 0.4f, .mScaleY = 0.39f, .mOffsetX = 1, .mOffsetY = 1},      // EYEWEAR_4
            {.mScaleX = 0.4115f, .mScaleY = 0.39f, .mOffsetX = 1, .mOffsetY = 1},   // EYEWEAR_5
            {.mScaleX = 0.4f, .mScaleY = 0.39f, .mOffsetY = 1},                     // EYEWEAR_6
            {.mScaleX = 0.9575f, .mScaleY = 0.9575f, .mOffsetX = 1, .mOffsetY = 1}, // EYEWEAR_7
            {.mScaleX = 0.425f, .mScaleY = 0.425f, .mOffsetX = 1, .mOffsetY = 1},   // EYEWEAR_8
            {.mScaleX = 0.51f, .mScaleY = 0.51f, .mOffsetX = 1, .mOffsetY = 1},     // EYEWEAR_9
            {.mScaleX = 0.4125f, .mScaleY = 0.4125f, .mOffsetX = 1, .mOffsetY = 1}, // EYEWEAR_10
            {.mScaleX = 0.425f, .mScaleY = 0.425f, .mOffsetX = 1, .mOffsetY = 1},   // EYEWEAR_11
            {.mScaleX = 0.475f, .mScaleY = 0.475f, .mOffsetX = 1, .mOffsetY = 1},   // EYEWEAR_12
            {.mScaleX = 0.85f, .mScaleY = 0.5f},                                    // EYEWEAR_13
            {.mScaleX = 0.45f, .mScaleY = 0.45f},                                   // EYEWEAR_14
            {.mScaleX = 0.5f, .mScaleY = 0.5f},                                     // EYEWEAR_15
            {.mScaleX = 0.45f, .mScaleY = 0.45f},                                   // EYEWEAR_16

            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetY = 40},                   // FACIALHAIR_1
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 10, .mOffsetY = 10},   // FACIALHAIR_2
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 7, .mOffsetY = 20},    // FACIALHAIR_3
            {.mScaleX = 0.6f, .mScaleY = 0.6f},                                   // FACIALHAIR_4
            {.mScaleX = 0.9f, .mScaleY = 0.9f, .mOffsetX = 12, .mOffsetY = 20},   // FACIALHAIR_5
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 8, .mOffsetY = 20},    // FACIALHAIR_6
            {.mScaleX = 0.4f, .mScaleY = 0.4f, .mOffsetY = 40},                   // FACIALHAIR_7
            {.mScaleX = 0.6f, .mScaleY = 0.6f},                                   // FACIALHAIR_8
            {.mScaleX = 0.6f, .mScaleY = 0.6f},                                   // FACIALHAIR_9
            {.mScaleX = 0.6f, .mScaleY = 0.6f},                                   // FACIALHAIR_10
            {.mScaleX = 0.5f, .mScaleY = 0.5f},                                   // FACIALHAIR_11
            {.mScaleX = 0.5f, .mScaleY = 0.5f},                                   // FACIALHAIR_12
            {.mScaleX = 0.6f, .mScaleY = 0.6f},                                   // FACIALHAIR_13
            {.mScaleX = 0.35f, .mScaleY = 0.35f, .mOffsetY = 40},                 // FACIALHAIR_14
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 20, .mOffsetY = 40},   // FACIALHAIR_15
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 20, .mOffsetY = 40},   // FACIALHAIR_16
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 7, .mOffsetY = 20},    // FACIALHAIR_17
            {.mScaleX = 0.6f, .mScaleY = 0.6f},                                   // FACIALHAIR_18
            {.mScaleX = 0.5f, .mScaleY = 0.5f},                                   // FACIALHAIR_19
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 30, .mOffsetY = 20},   // FACIALHAIR_20
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 30, .mOffsetY = 20},   // FACIALHAIR_21
            {.mScaleX = 0.35f, .mScaleY = 0.35f, .mOffsetX = 10, .mOffsetY = 20}, // FACIALHAIR_22
            {.mScaleX = 0.6f, .mScaleY = 0.6f, .mOffsetX = 20, .mOffsetY = 20},   // FACIALHAIR_23
            {.mScaleX = 0.6f, .mScaleY = 0.6f},                                   // FACIALHAIR_24

            {.mScaleX = 0.475f, .mScaleY = 0.475f}, // TIDBITS_1
            {.mScaleX = 0.48f, .mScaleY = 0.44f},   // TIDBITS_2
            {.mScaleX = 0.75f, .mScaleY = 0.75f},   // TIDBITS_3
            {.mScaleX = 0.52f, .mScaleY = 0.52f},   // TIDBITS_4
            {.mScaleX = 0.48f, .mScaleY = 0.48f},   // TIDBITS_5
            {.mScaleX = 0.48f, .mScaleY = 0.48f},   // TIDBITS_6
            {.mScaleX = 0.49f, .mScaleY = 0.49f},   // TIDBITS_7
            {.mScaleX = 0.515f, .mScaleY = 0.515f}, // TIDBITS_8
            {.mScaleX = 1.0f, .mScaleY = 1.0f},     // TIDBITS_9
            {.mScaleX = 0.515f, .mScaleY = 0.515f}, // TIDBITS_10
            {.mScaleX = 0.5f, .mScaleY = 0.5f},     // TIDBITS_11
            {.mScaleX = 1.0f, .mScaleY = 1.0f},     // TIDBITS_12
            {.mScaleX = 0.875f, .mScaleY = 0.625f}, // TIDBITS_13
            {.mScaleX = 1.0f, .mScaleY = 1.0f},     // TIDBITS_14

            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_1
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_2
            {.mScaleX = 0.925f, .mScaleY = 0.7125f},                            // ACCESSORY_3
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_4
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_5
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_6
            {.mScaleX = 1.0f, .mScaleY = 0.95f},                                // ACCESSORY_7
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_8
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_9
            {.mScaleX = 0.425f, .mScaleY = 0.425f},                             // ACCESSORY_10
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_11
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_12
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_13
            {.mScaleX = 0.5f, .mScaleY = 0.5f, .mOffsetX = 20, .mOffsetY = 20}, // ACCESSORY_14
            {.mScaleX = 0.31125f, .mScaleY = 0.31125f},                         // ACCESSORY_15

            // Background items use the default thumbnail layout.
        },
    },
};

struct PageDefinition {
  Image **mButtonImage;
  Image **mButtonOverImage;
  Image **mButtonSelectedImage;
  ZombatarItem mFirstItem;
  int mItemCount;
  int Zombatar::*mItem; // nullptr when the page only picks a color
  int Zombatar::*mColor;
};

constexpr int FACIAL_HAIRS_ON_FIRST_SUBPAGE = 17;

constexpr Sexy::EnumArray<PageDefinition, ZombatarPage::NUM_ZOMBATAR_PAGES> PAGE_DEFINITIONS = {
    {
        {
            {
                // SKIN
                .mButtonImage = &IMAGE_ZOMBATAR_SKIN_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_SKIN_BUTTON,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_SKIN_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_CLOTHES_1,
                .mItemCount = -1,
                .mItem = nullptr,
                .mColor = &Zombatar::mSkinColor,
            },
            {
                // HAIR
                .mButtonImage = &IMAGE_ZOMBATAR_HAIR_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_HAIR_BUTTON_OVER,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_HAIR_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_HAIR_1,
                .mItemCount = 16,
                .mItem = &Zombatar::mHair,
                .mColor = &Zombatar::mHairColor,
            },
            {
                // FACIAL_HAIR
                .mButtonImage = &IMAGE_ZOMBATAR_FACIAL_HAIR_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_FACIAL_HAIR_BUTTON_OVER,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_FACIAL_HAIR_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_FACIALHAIR_1,
                .mItemCount = 24,
                .mItem = &Zombatar::mFacialHair,
                .mColor = &Zombatar::mFacialHairColor,
            },
            {
                // TIDBITS
                .mButtonImage = &IMAGE_ZOMBATAR_TIDBITS_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_TIDBITS_BUTTON_OVER,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_TIDBITS_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_TIDBITS_1,
                .mItemCount = 14,
                .mItem = &Zombatar::mTidbits,
                .mColor = &Zombatar::mTidbitsColor,
            },
            {
                // EYEWEAR
                .mButtonImage = &IMAGE_ZOMBATAR_EYEWEAR_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_EYEWEAR_BUTTON_OVER,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_EYEWEAR_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_EYEWEAR_1,
                .mItemCount = 16,
                .mItem = &Zombatar::mEyewear,
                .mColor = &Zombatar::mEyewearColor,
            },
            {
                // CLOTHES
                .mButtonImage = &IMAGE_ZOMBATAR_CLOTHES_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_CLOTHES_BUTTON_OVER,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_CLOTHES_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_CLOTHES_1,
                .mItemCount = 12,
                .mItem = &Zombatar::mClothes,
                .mColor = &Zombatar::mClothesColor,
            },
            {
                // ACCESSORIES
                .mButtonImage = &IMAGE_ZOMBATAR_ACCESSORY_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_ACCESSORY_BUTTON_OVER,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_ACCESSORY_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_ACCESSORY_1,
                .mItemCount = 15,
                .mItem = &Zombatar::mAccessories,
                .mColor = &Zombatar::mAccessoriesColor,
            },
            {
                // HATS
                .mButtonImage = &IMAGE_ZOMBATAR_HATS_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_HATS_BUTTON_OVER,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_HATS_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_HATS_1,
                .mItemCount = 14,
                .mItem = &Zombatar::mHat,
                .mColor = &Zombatar::mHatColor,
            },
            {
                // BACKDROPS
                .mButtonImage = &IMAGE_ZOMBATAR_BACKDROPS_BUTTON,
                .mButtonOverImage = &IMAGE_ZOMBATAR_BACKDROPS_BUTTON_OVER,
                .mButtonSelectedImage = &IMAGE_ZOMBATAR_BACKDROPS_BUTTON_HIGHLIGHT,
                .mFirstItem = ZombatarItem::ZOMBATAR_BACKGROUND_CRAZYDAVE,
                .mItemCount = 5,
                .mItem = &Zombatar::mBackdrop,
                .mColor = &Zombatar::mBackdropColor,
            },
        },
    },
};

int ItemTypeOffset(ZombatarPage thePage) {
  return static_cast<int>(PAGE_DEFINITIONS[thePage].mFirstItem);
}

void SetButtonImages(GameButton &theButton, Image *theImage, Image *theOverImage) {
  theButton.mButtonImage = theImage;
  theButton.mOverImage = theOverImage;
  theButton.mDownImage = theOverImage;
}

std::unique_ptr<GameButton> MakeImageButton(int theId, Image *theImage, Image *theOverImage, int theX, int theY) {
  std::unique_ptr<GameButton> aButton = std::make_unique<GameButton>(theId);
  SetButtonImages(*aButton, theImage, theOverImage);
  aButton->Resize(theX, theY, theOverImage->mWidth, theOverImage->mHeight);
  return aButton;
}

} // namespace

const Color &GetZombatarSkinColor(int theColorIndex) {
  if (theColorIndex < 0 || theColorIndex >= static_cast<int>(SKIN_COLORS.size())) {
    return SKIN_COLORS[0];
  }
  return SKIN_COLORS[theColorIndex];
}

const Color &GetZombatarMoreColor(int theColorIndex) {
  if (theColorIndex < 0 || theColorIndex >= static_cast<int>(MORE_COLORS.size())) {
    return MORE_COLORS[MORE_COLORS.size() - 1];
  }
  return MORE_COLORS[theColorIndex];
}

bool ZombatarItemAllowsColor(int theItem) {
  return theItem >= 0 && theItem < static_cast<int>(ZombatarItem::NUM_ZOMBATAR_ITEMS) && PORTRAIT_ITEMS[theItem].mAllowColor;
}

ZombatarWidget::ZombatarWidget(LawnApp *theApp) : mApp(theApp) {
  mWidth = BOARD_WIDTH;
  mHeight = BOARD_HEIGHT;
  if (mApp->mPlayerInfo != nullptr && mApp->mPlayerInfo->mNumZombatars <= 0) {
    mState = ZombatarState::STATE_AVATAR_CREATION;
  } else {
    mState = ZombatarState::STATE_AVATAR_LIST;
  }
  TodLoadResources("DelayLoad_Almanac");
  TodLoadResources("DelayLoad_Zombatar");
  ResetPortrait();

  CreateNavigationButtons();
  CreateDeleteButton();
  CreatePageButtons();
  CreateZombie();
  LayOutPickerRects();

  ChangePage(mPage);
  ChangeState(mState);
}

void ZombatarWidget::CreateNavigationButtons() {
  mBackButton = MakeImageButton(ZOMBATAR_BACK, IMAGE_BLANK, IMAGE_ZOMBATAR_MAINMENUBACK_HIGHLIGHT, 278, 528);
  mViewButton = MakeImageButton(ZOMBATAR_VIEW, IMAGE_ZOMBATAR_VIEW_BUTTON, IMAGE_ZOMBATAR_VIEW_BUTTON_HIGHLIGHT, 65, 472);
  mFinishedButton = MakeImageButton(ZOMBATAR_FINISHED, IMAGE_ZOMBATAR_FINISHED_BUTTON, IMAGE_ZOMBATAR_FINISHED_BUTTON_HIGHLIGHT, 445, 472);
  mAvatarBackButton = MakeImageButton(ZOMBATAR_BACK_AVATAR, IMAGE_ZOMBATAR_BACK_BUTTON, IMAGE_ZOMBATAR_BACK_BUTTON_HIGHLIGHT, 385, 345);
  mNewZombatarButton = MakeImageButton(ZOMBATAR_NEW, IMAGE_ZOMBATAR_NEWZOMBIE_BUTTON, IMAGE_ZOMBATAR_NEWZOMBIE_BUTTON_HIGHLIGHT, 195, 395);
  mNextButton = MakeImageButton(ZOMBATAR_NEXT_PORTRAIT, IMAGE_ZOMBATAR_NEXT_BUTTON, IMAGE_ZOMBATAR_NEXT_BUTTON_HIGHLIGHT, 467, 398);
  mPrevButton = MakeImageButton(ZOMBATAR_PREV_BUTTON, IMAGE_ZOMBATAR_PREV_BUTTON, IMAGE_ZOMBATAR_PREV_BUTTON_HIGHLIGHT, 120, 398);
  mNextPageButton = MakeImageButton(ZOMBATAR_NEXT_PAGE, IMAGE_ZOMBATAR_NEXT_BUTTON, IMAGE_ZOMBATAR_NEXT_BUTTON_HIGHLIGHT, 497, 372);
  mPrevPageButton = MakeImageButton(ZOMBATAR_PREV_PAGE, IMAGE_ZOMBATAR_PREV_BUTTON, IMAGE_ZOMBATAR_PREV_BUTTON_HIGHLIGHT, 175, 372);
}

void ZombatarWidget::CreateDeleteButton() {
  mDeleteZombatarButton = std::make_unique<GameButton>(ZOMBATAR_DELETE);
  mDeleteZombatarButton->mButtonImage = IMAGE_BLANK;
  mDeleteZombatarButton->mOverImage = IMAGE_BLANK;
  mDeleteZombatarButton->mDownImage = IMAGE_BLANK;
  mDeleteZombatarButton->SetLabel("[ZOMBATAR_DELETE_BUTTON2]");
  mDeleteZombatarButton->SetFont(FONT_DWARVENTODCRAFT12);
  mDeleteZombatarButton->mColors[0] = Color(255, 255, 255);
  mDeleteZombatarButton->mColors[1] = Color(0, 255, 40);
  mDeleteZombatarButton->Resize(337, 145, FONT_DWARVENTODCRAFT12->StringWidth(mDeleteZombatarButton->mLabel), 20);
}

void ZombatarWidget::CreatePageButtons() {
  for (ZombatarPage const aPage : EnumRange(ZombatarPage::PAGE_SKIN, ZombatarPage::NUM_ZOMBATAR_PAGES)) {
    const PageDefinition &aDef = PAGE_DEFINITIONS[aPage];
    Image const *aSelectedImage = *aDef.mButtonSelectedImage;
    std::unique_ptr<GameButton> aButton = std::make_unique<GameButton>(ZOMBATAR_PAGE + static_cast<int>(aPage));
    SetButtonImages(*aButton, *aDef.mButtonImage, *aDef.mButtonOverImage);
    aButton->Resize(58, 128 + static_cast<int>(aPage) * 36, aSelectedImage->mWidth, aSelectedImage->mHeight);
    mPageButtons[aPage] = std::move(aButton);
  }
}

void ZombatarWidget::CreateZombie() {
  mZombie = std::make_unique<Zombies::Flag>();
  mZombie->mBoard = nullptr;
  mZombie->ZombieInitialize(0, false, nullptr, Zombie::ZOMBIE_WAVE_UI);
  mZombie->mPosX = 641;
  mZombie->mPosY = 350;
  mZombie->mCosmetics.SetupZombatar(*mZombie);
  mZombie->mCosmetics.mZombatar = mZombatar;
}

void ZombatarWidget::LayOutPickerRects() {
  for (int i = 0; i < 18; i++) {
    mColorRects[i] = Rect(238 + (i % 9) * (Sexy::IMAGE_ZOMBATAR_COLORPICKER->mWidth + 4),
                          367 + (i / 9) * (Sexy::IMAGE_ZOMBATAR_COLORPICKER->mHeight + 4),
                          Sexy::IMAGE_ZOMBATAR_COLORPICKER->mWidth,
                          Sexy::IMAGE_ZOMBATAR_COLORPICKER->mHeight);
  }

  for (int i = 0; i < 18; i++) {
    mItemRects[i] = Rect(166 + (i % 6) * (Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mWidth - 4),
                         137 + (i / 6) * (Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mHeight - 1), Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mWidth, Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mHeight);
  }
}

ZombatarWidget::~ZombatarWidget() {
  if (mZombie && mApp->mEffectSystem) {
    mZombie->DieNoLoot();
  }
}

void ZombatarWidget::ChangePage(ZombatarPage thePage) {
  mSubPage = 0;
  mMaxSubPages = thePage == ZombatarPage::PAGE_FACIAL_HAIR ? 1 : 0;

  GameButton &anOldButton = *mPageButtons[mPage];
  SetButtonImages(anOldButton, *PAGE_DEFINITIONS[mPage].mButtonImage, *PAGE_DEFINITIONS[mPage].mButtonOverImage);
  anOldButton.mDisabled = false;

  mPage = thePage;

  GameButton &aNewButton = *mPageButtons[mPage];
  SetButtonImages(aNewButton, *PAGE_DEFINITIONS[mPage].mButtonSelectedImage, *PAGE_DEFINITIONS[mPage].mButtonSelectedImage);
  aNewButton.mDisabled = true;

  UpdateSubPageButtons();
}

void ZombatarWidget::ChangeState(ZombatarState theState) {
  if (theState == ZombatarState::STATE_AVATAR_CREATION) {
    mFinishedButton->mX = 445;
    mFinishedButton->mY = 472;
  } else if (theState == ZombatarState::STATE_CONFIRM) {
    mFinishedButton->mX = 155;
    mFinishedButton->mY = 345;
  }

  mState = theState;
  mViewButton->mDisabled = mState != ZombatarState::STATE_AVATAR_CREATION;
  for (std::unique_ptr<GameButton> &aButton : mPageButtons) {
    aButton->mDisabled = mState != ZombatarState::STATE_AVATAR_CREATION;
  }

  mAvatarBackButton->mDisabled = mState != ZombatarState::STATE_CONFIRM;
  mFinishedButton->mDisabled = mState == ZombatarState::STATE_AVATAR_LIST;
  UpdateSubPageButtons();
  mNewZombatarButton->mDisabled = mState != ZombatarState::STATE_AVATAR_LIST;
  UpdatePortraitButtons();
  mDeleteZombatarButton->mDisabled = mState != ZombatarState::STATE_AVATAR_LIST;
}

void ZombatarWidget::UpdatePortraitButtons() const {
  mNextButton->mDisabled = mState != ZombatarState::STATE_AVATAR_LIST || ((mApp->mPlayerInfo != nullptr) && mApp->mPlayerInfo->mZombatarIndex == mApp->mPlayerInfo->mNumZombatars - 1);
  mPrevButton->mDisabled = mState != ZombatarState::STATE_AVATAR_LIST || ((mApp->mPlayerInfo != nullptr) && mApp->mPlayerInfo->mZombatarIndex == 0);
}

void ZombatarWidget::UpdateSubPageButtons() const {
  bool const aDisabled = mState != ZombatarState::STATE_AVATAR_CREATION || mPage != ZombatarPage::PAGE_FACIAL_HAIR;
  mNextPageButton->mDisabled = aDisabled || mSubPage == mMaxSubPages;
  mPrevPageButton->mDisabled = aDisabled || mSubPage == 0;
}

bool ZombatarWidget::IsAnyPageButtonHovered() {
  return std::ranges::any_of(mPageButtons, [](const std::unique_ptr<GameButton> &theButton) {
    return theButton->IsMouseOver();
  });
}

int ZombatarWidget::GetPageColorIndex(ZombatarPage thePage) {
  return mZombatar.*PAGE_DEFINITIONS[thePage].mColor;
}

int ZombatarWidget::GetPageItemIndex(ZombatarPage thePage) {
  int Zombatar::*const anItem = PAGE_DEFINITIONS[thePage].mItem;
  return anItem != nullptr ? mZombatar.*anItem : -1;
}

int ZombatarWidget::GetItemCount(ZombatarPage thePage) const {
  int const aCount = PAGE_DEFINITIONS[thePage].mItemCount;
  if (thePage != ZombatarPage::PAGE_FACIAL_HAIR) {
    return aCount;
  }
  return mSubPage == 0 ? FACIAL_HAIRS_ON_FIRST_SUBPAGE : aCount - FACIAL_HAIRS_ON_FIRST_SUBPAGE;
}

bool ZombatarWidget::IsSlotUsed(int theSlot) const {
  // Every page ends with a "none" slot, except the backdrops: there is always one
  return mPage != ZombatarPage::PAGE_BACKDROPS || theSlot != GetItemCount(mPage);
}

bool ZombatarWidget::CanColorSelectedItem() {
  if (mPage == ZombatarPage::PAGE_SKIN) {
    return true;
  }

  int const anItemIndex = GetPageItemIndex(mPage);
  return anItemIndex != -1 && ZombatarItemAllowsColor(ItemTypeOffset(mPage) + anItemIndex);
}

int ZombatarWidget::GetColorCount() const {
  return mPage == ZombatarPage::PAGE_SKIN ? static_cast<int>(SKIN_COLORS.size()) : static_cast<int>(MORE_COLORS.size());
}

int ZombatarWidget::FindHoveredSlot(int theIgnoredSlot) {
  for (int i = 0; i < GetItemCount(mPage) + 1; i++) {
    if (i != theIgnoredSlot && IsSlotUsed(i) && mItemRects[i].Contains(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY)) {
      return i;
    }
  }
  return -1;
}

int ZombatarWidget::FindHoveredColor(int theIgnoredColor) {
  for (int i = 0; i < GetColorCount(); i++) {
    if (i != theIgnoredColor && mColorRects[i].Contains(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY)) {
      return i;
    }
  }
  return -1;
}

void ZombatarWidget::DrawCurrentPortrait(Graphics *g, int theX, int theY) const {
  DrawIndexedPortrait(-1, g, theX, theY);
}

void ZombatarWidget::DrawIndexedPortrait(int theIndex, Graphics *g, int theX, int theY) const {
  TOD_ASSERT(theIndex < mApp->mPlayerInfo->mNumZombatars);
  if (theIndex >= MAX_NUM_ZOMBATARS) {
    return;
  }
  Zombatar aZombatar{};

  if (theIndex >= 0) {
    aZombatar = mApp->mPlayerInfo->mZombatars[theIndex];
  } else {
    aZombatar = mZombatar; // the placeholder/ current zombatar
  }
  int const aSkinIndex = aZombatar.mSkinColor;

  g->PushState();
  g->Translate(theX, theY);
  g->SetColorizeImages(true);
  g->SetColor(Color::WHITE);
  DrawPortraitItem(static_cast<int>(ZombatarItem::ZOMBATAR_BACKGROUND_CRAZYDAVE) + aZombatar.mBackdrop, g, aZombatar);
  g->SetColor(GetZombatarSkinColor(aSkinIndex));
  g->DrawImage(Sexy::IMAGE_ZOMBATAR_ZOMBIE_BLANK_SKIN, 38, 40);
  g->SetColor(Color::WHITE);

  g->SetColorizeImages(false);

  g->DrawImage(Sexy::IMAGE_ZOMBATAR_ZOMBIE_BLANK, 38, 40);
  g->Translate(38, 40);
  if (aZombatar.mClothes != -1) {
    DrawPortraitItem(static_cast<int>(ZombatarItem::ZOMBATAR_CLOTHES_1) + aZombatar.mClothes, g, aZombatar);
  }
  if (aZombatar.mAccessories != -1) {
    DrawPortraitItem(static_cast<int>(ZombatarItem::ZOMBATAR_ACCESSORY_1) + aZombatar.mAccessories, g, aZombatar);
  }
  if (aZombatar.mTidbits != -1) {
    DrawPortraitItem(static_cast<int>(ZombatarItem::ZOMBATAR_TIDBITS_1) + aZombatar.mTidbits, g, aZombatar);
  }
  if (aZombatar.mFacialHair != -1) {
    DrawPortraitItem(static_cast<int>(ZombatarItem::ZOMBATAR_FACIALHAIR_1) + aZombatar.mFacialHair, g, aZombatar);
  }
  if (aZombatar.mHair != -1) {
    DrawPortraitItem(static_cast<int>(ZombatarItem::ZOMBATAR_HAIR_1) + aZombatar.mHair, g, aZombatar);
  }
  if (aZombatar.mEyewear != -1) {
    DrawPortraitItem(static_cast<int>(ZombatarItem::ZOMBATAR_EYEWEAR_1) + aZombatar.mEyewear, g, aZombatar);
  }
  if (aZombatar.mHat != -1) {
    DrawPortraitItem(static_cast<int>(ZombatarItem::ZOMBATAR_HATS_1) + aZombatar.mHat, g, aZombatar);
  }

  g->PopState();
}

void ZombatarWidget::DrawPortraitItem(int theItem, Graphics *g, const Zombatar &theZombatarInstance) {
  if (theItem < 0 || theItem >= static_cast<int>(ZombatarItem::NUM_ZOMBATAR_ITEMS)) {
    return;
  }

  g->PushState();
  PortraitItem const anItem = PORTRAIT_ITEMS[theItem];

  g->SetColorizeImages(true);
  g->SetColor(Color::WHITE);
  if (anItem.mAllowColor) {
    if (theItem >= static_cast<int>(ZombatarItem::ZOMBATAR_HATS_1) && theItem <= static_cast<int>(ZombatarItem::ZOMBATAR_HATS_14)) {
      g->SetColor(GetZombatarMoreColor(theZombatarInstance.mHatColor));
    } else if (theItem >= static_cast<int>(ZombatarItem::ZOMBATAR_HAIR_1) && theItem <= static_cast<int>(ZombatarItem::ZOMBATAR_HAIR_16)) {
      g->SetColor(GetZombatarMoreColor(theZombatarInstance.mHairColor));
    } else if (theItem >= static_cast<int>(ZombatarItem::ZOMBATAR_EYEWEAR_1) && theItem <= static_cast<int>(ZombatarItem::ZOMBATAR_EYEWEAR_16)) {
      g->SetColor(GetZombatarMoreColor(theZombatarInstance.mEyewearColor));
    } else if (theItem >= static_cast<int>(ZombatarItem::ZOMBATAR_FACIALHAIR_1) && theItem <= static_cast<int>(ZombatarItem::ZOMBATAR_FACIALHAIR_24)) {
      g->SetColor(GetZombatarMoreColor(theZombatarInstance.mFacialHairColor));
    } else if (theItem >= static_cast<int>(ZombatarItem::ZOMBATAR_TIDBITS_1) && theItem <= static_cast<int>(ZombatarItem::ZOMBATAR_TIDBITS_14)) {
      g->SetColor(GetZombatarMoreColor(theZombatarInstance.mTidbitsColor));
    } else if (theItem >= static_cast<int>(ZombatarItem::ZOMBATAR_ACCESSORY_1) && theItem <= static_cast<int>(ZombatarItem::ZOMBATAR_ACCESSORY_15)) {
      g->SetColor(GetZombatarMoreColor(theZombatarInstance.mAccessoriesColor));
    } else if (theItem >= static_cast<int>(ZombatarItem::ZOMBATAR_BACKGROUND_CRAZYDAVE) && theItem <= static_cast<int>(ZombatarItem::ZOMBATAR_BACKGROUND_BLANK)) {
      g->SetColor(GetZombatarMoreColor(theZombatarInstance.mBackdropColor));
    }
  }
  if (anItem.mColor == nullptr) {
    g->DrawImage(*anItem.mLine, anItem.mOffsetX, anItem.mOffsetY);
  } else {
    g->DrawImage(*anItem.mColor, anItem.mOffsetX, anItem.mOffsetY);
    g->SetColor(Color::WHITE);
    g->DrawImage(*anItem.mLine, anItem.mOffsetX + anItem.mColorOffsetX, anItem.mOffsetY + anItem.mColorOffsetY);
  }
  g->PopState();
}

void ZombatarWidget::Draw(Graphics *g) {
  if (mApp->mPlayerInfo == nullptr) {
    return; // no need to draw zombatar if the save file isn't created.
  }
  mApp->DrawBackground(g, IMAGE_ZOMBATAR_MAIN_BG);
  mBackButton->Draw(g);

  g->ClipRect(600, 300, 170, 200);
  g->DrawImage(IMAGE_ALMANAC_GROUNDDAY, 600, 300);

  Graphics aZombieGraphics = Graphics(*g);
  mZombie->BeginDraw(&aZombieGraphics);
  mZombie->mRenderer.Draw(*mZombie, &aZombieGraphics);

  g->ClearClipRect();

  DrawCurrentPortrait(g, 592, 115);

  g->DrawImage(IMAGE_ZOMBATAR_DISPLAY_WINDOW, 5, 0);

  g->DrawImage(IMAGE_ZOMBATAR_WIDGET_BG, WIDGET_X, WIDGET_Y);

  if (mState == ZombatarState::STATE_AVATAR_LIST) {
    DrawAvatarList(g);
    return;
  }

  g->DrawImage(IMAGE_ZOMBATAR_WIDGET_INNER_BG, WIDGET_X + 127, WIDGET_Y + 100);
  g->DrawImage(IMAGE_ZOMBATAR_COLORS_BG, 221, 335);

  for (int i = 0; i < GetItemCount(mPage) + 1; i++) {
    if (IsSlotUsed(i)) {
      DrawItemSlot(g, i);
    }
  }

  DrawColorPicker(g);

  if (mPage == ZombatarPage::PAGE_SKIN) {
    TodDrawStringWrapped(g, "[ZOMBATAR_START_TEXT]", Rect(145, 185, 420, 120), Sexy::FONT_DWARVENTODCRAFT15,
                         Color(208, 190, 44), DrawStringJustification::DS_ALIGN_CENTER);
  }

  if (mMaxSubPages > 0) {
    DrawSubPageButtons(g);
  }

  DrawPageButtons(g);

  if (mTransitionTimer == 0 && mApp->mPlayerInfo->mNumZombatars > 0) {
    mViewButton->Draw(g);
  }

  DrawConfirmation(g);

  mFinishedButton->Draw(g);
}

void ZombatarWidget::DrawAvatarList(Graphics *g) const {
  TodDrawString(g, std::format("{} / {}", mApp->mPlayerInfo->mZombatarIndex + 1, mApp->mPlayerInfo->mNumZombatars), 221, 161, Sexy::FONT_BRIANNETOD12, Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT);
  g->ClipRect(58, 113, 497, 365);

  for (int i = 0; i < mApp->mPlayerInfo->mNumZombatars; i++) {
    int const x = 220 + (i - mApp->mPlayerInfo->mZombatarIndex) * 220;
    DrawIndexedPortrait(i, g, x, 175);
  }
  g->ClearClipRect();
  mNewZombatarButton->Draw(g);
  if (!mNextButton->mDisabled) {
    mNextButton->Draw(g);
  }
  if (!mPrevButton->mDisabled) {
    mPrevButton->Draw(g);
  }
  mDeleteZombatarButton->Draw(g);
}

void ZombatarWidget::DrawItemSlot(Graphics *g, int theSlot) {
  const Rect &aRect = mItemRects[theSlot];
  bool const aIsNoneSlot = GetItemCount(mPage) == theSlot;
  bool const aIsSelected = GetPageItemIndex(mPage) == theSlot + mSubPage * FACIAL_HAIRS_ON_FIRST_SUBPAGE;

  g->SetColor(Color::WHITE);
  g->SetColorizeImages(true);

  if (!aIsSelected && !aRect.Contains(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY)) {
    g->SetColor(aIsNoneSlot ? Color(155, 155, 155) : Color(155, 155, 175));
  }

  Image *aBGImage = Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG;
  if (aIsNoneSlot) {
    aBGImage = Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG_NONE;
  } else if (aIsSelected) {
    aBGImage = Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG_HIGHLIGHT;
  }
  g->DrawImage(aBGImage, aRect, Rect(0, 0, Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mWidth, Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mHeight));

  if (!aIsNoneSlot) {
    if (g->mColor.mRed < 255) {
      g->SetColor(Color(255, 255, 255, 100));
    }
    DrawItemThumbnail(g, ItemTypeOffset(mPage) + theSlot + mSubPage * FACIAL_HAIRS_ON_FIRST_SUBPAGE, aRect);
  }

  g->SetColorizeImages(false);
}

void ZombatarWidget::DrawItemThumbnail(Graphics *g, int theItem, const Rect &theRect) const {
  const ThumbnailLayout &aLayout = THUMBNAIL_LAYOUTS[theItem];
  int const anAdjustX = static_cast<int>(aLayout.mOffsetX * aLayout.mScaleX);
  int const anAdjustY = static_cast<int>(aLayout.mOffsetY * aLayout.mScaleY);
  int const aPosX = theRect.mX + 9 + anAdjustX;
  int const aPosY = theRect.mY + 9 + anAdjustY;

  if (mPage == ZombatarPage::PAGE_CLOTHES) {
    DrawBareZombieThumbnail(g, theRect);
  }

  const PortraitItem &anItem = PORTRAIT_ITEMS[theItem];
  if (anItem.mColor != nullptr && *anItem.mColor != nullptr) {
    TodDrawImageScaledF(g, *anItem.mColor, aPosX, aPosY, aLayout.mScaleX, aLayout.mScaleY);
  }

  if (anItem.mLine != nullptr && *anItem.mLine != nullptr) {
    TodDrawImageScaledF(g, *anItem.mLine,
                        aPosX + (anItem.mColorOffsetX * aLayout.mScaleX),
                        aPosY + (anItem.mColorOffsetY * aLayout.mScaleY), aLayout.mScaleX, aLayout.mScaleY);
  }
}

void ZombatarWidget::DrawBareZombieThumbnail(Graphics *g, const Rect &theRect) {
  g->PushState();
  g->SetClipRect(theRect.mX + 8, theRect.mY + 8, Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mWidth - 20, Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mHeight - 20);
  g->SetColor(Color(SKIN_COLORS[0].mRed, SKIN_COLORS[0].mGreen, SKIN_COLORS[0].mBlue, g->mColor.mAlpha));
  float const aScaleX = static_cast<float>(Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mWidth) / Sexy::IMAGE_ZOMBATAR_ZOMBIE_BLANK_SKIN->mWidth;
  float const aScaleY = static_cast<float>(Sexy::IMAGE_ZOMBATAR_ACCESSORY_BG->mHeight) / Sexy::IMAGE_ZOMBATAR_ZOMBIE_BLANK_SKIN->mHeight;
  TodDrawImageScaledF(g, Sexy::IMAGE_ZOMBATAR_ZOMBIE_BLANK_SKIN, theRect.mX - 10, theRect.mY - 10, aScaleX, aScaleY);
  g->SetColor(Color(255, 255, 255, g->mColor.mAlpha));
  TodDrawImageScaledF(g, Sexy::IMAGE_ZOMBATAR_ZOMBIE_BLANK, theRect.mX - 10, theRect.mY - 10, aScaleX, aScaleY);
  g->PopState();
}

void ZombatarWidget::DrawColorPicker(Graphics *g) {
  if (!CanColorSelectedItem()) {
    const char *aMessage = GetPageItemIndex(mPage) == -1 ? "[ZOMBATAR_COLOR_ITEM_NOT_CHOSEN]" : "[ZOMBATAR_COLOR_NOT_APPLICABLE]";
    TodDrawString(g, aMessage, 349, 394, Sexy::FONT_BRIANNETOD12, Color(255, 255, 255), DrawStringJustification::DS_ALIGN_CENTER);
    return;
  }

  int const aCurrentItemColor = GetPageColorIndex(mPage);
  for (int i = 0; i < GetColorCount(); i++) {
    g->SetColorizeImages(true);
    g->SetColor(mPage == ZombatarPage::PAGE_SKIN ? SKIN_COLORS[i] : MORE_COLORS[i]);
    if (aCurrentItemColor != i) {
      g->mColor.mAlpha = 66;
      if (mColorRects[i].Contains(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY)) {
        g->mColor.mAlpha = 127;
      }
    }

    g->DrawImage(
        i == 17 ? Sexy::IMAGE_ZOMBATAR_COLORPICKER_NONE : Sexy::IMAGE_ZOMBATAR_COLORPICKER, mColorRects[i],
        Rect(0, 0, Sexy::IMAGE_ZOMBATAR_COLORPICKER->mWidth, Sexy::IMAGE_ZOMBATAR_COLORPICKER->mHeight));
    g->SetColorizeImages(false);
  }
}

void ZombatarWidget::DrawSubPageButtons(Graphics *g) const {
  TodDrawString(g, StrFormat(TodStringTranslate("[ZOMBATAR_PAGE]").c_str(), mSubPage + 1, mMaxSubPages + 1), 348, 441, Sexy::FONT_BRIANNETOD12, Color(0, 0, 0), DrawStringJustification::DS_ALIGN_CENTER);
  g->SetColorizeImages(true);
  g->SetColor(Color::WHITE);

  g->PushState();

  if (mNextPageButton->mDisabled) {
    g->mColor.mAlpha = 44;
  }
  mNextPageButton->Draw(g);

  g->PopState();
  g->PushState();

  if (mPrevPageButton->mDisabled) {
    g->mColor.mAlpha = 44;
  }
  mPrevPageButton->Draw(g);

  g->PopState();
  g->SetColorizeImages(false);
}

void ZombatarWidget::DrawPageButtons(Graphics *g) {
  for (std::unique_ptr<GameButton> &aButton : mPageButtons) {
    aButton->Draw(g);
  }
}

void ZombatarWidget::DrawConfirmation(Graphics *g) const {
  if (mState == ZombatarState::STATE_CONFIRM_TRANSITION || mState == ZombatarState::STATE_AVATAR_TRANSITION) {
    bool aIsOpening = mState == ZombatarState::STATE_CONFIRM_TRANSITION;
    auto const anAnimate = [&](int theClosedValue, int theOpenValue) {
      return TodAnimateCurve(0, TIME_TRANSITION_END, mTransitionTimer, aIsOpening ? theClosedValue : theOpenValue, aIsOpening ? theOpenValue : theClosedValue, TodCurves::CURVE_LINEAR);
    };

    g->SetColorizeImages(true);
    g->SetColor(Color::WHITE);
    g->mColor.mAlpha = anAnimate(0, 255);
    g->DrawImage(IMAGE_ZOMBATAR_WIDGET_BG, WIDGET_X, WIDGET_Y);
    g->SetColorizeImages(false);

    mFinishedButton->mX = anAnimate(445, 155);
    mFinishedButton->mY = anAnimate(472, 345);
  } else if (mState == ZombatarState::STATE_CONFIRM) {
    g->DrawImage(IMAGE_ZOMBATAR_WIDGET_BG, WIDGET_X, WIDGET_Y);
    mAvatarBackButton->Draw(g);
    TodDrawString(g, "[ZOMBATAR_FINISHED_WARNING_HEADER]", 305, 185, Sexy::FONT_HOUSEOFTERROR28, Color(254, 227, 0), DrawStringJustification::DS_ALIGN_CENTER);
    TodDrawString(g, "[ZOMBATAR_FINISHED_BUTTON_TEXT]", 195, 335, Sexy::FONT_BRIANNETOD12, Color(255, 255, 255), DrawStringJustification::DS_ALIGN_CENTER);
    TodDrawString(g, "[ZOMBATAR_BACK_BUTTON_TEXT]", 435, 335, Sexy::FONT_BRIANNETOD12, Color(255, 255, 255), DrawStringJustification::DS_ALIGN_CENTER);
    TodDrawStringWrapped(g, "[ZOMBATAR_FINISHED_WARNING_TEXT]", Rect(70, 225, 480, 80), Sexy::FONT_CONTINUUMBOLD14, Color(255, 255, 255), DrawStringJustification::DS_ALIGN_CENTER);
  }
}

void ZombatarWidget::Update() {
  if (mX >= mApp->GetScreenWidth() && mTransitionTimer == 0 && !mHasFocus) {
    return;
  }

  MarkDirty();
  mZombie->Update();
  mBackButton->Update();
  mViewButton->Update();
  mFinishedButton->Update();
  mAvatarBackButton->Update();
  mNewZombatarButton->Update();
  mNextButton->Update();
  mPrevButton->Update();
  mNextPageButton->Update();
  mPrevPageButton->Update();
  mDeleteZombatarButton->Update();
  for (std::unique_ptr<GameButton> &aButton : mPageButtons) {
    aButton->Update();
  }

  if (mHasFocus) {
    mApp->SetCursor(IsAnyButtonHovered() || IsAnyPickerHovered() ? CURSOR_HAND : CURSOR_POINTER);
  }

  if (mState == ZombatarState::STATE_AVATAR_TRANSITION || mState == ZombatarState::STATE_CONFIRM_TRANSITION) {
    mTransitionTimer++;
    if (mTransitionTimer > TIME_TRANSITION_END) {
      ChangeState(mState == ZombatarState::STATE_AVATAR_TRANSITION ? ZombatarState::STATE_AVATAR_CREATION : ZombatarState::STATE_CONFIRM);
      mTransitionTimer = 0;
    }
  }
}

bool ZombatarWidget::IsAnyButtonHovered() {
  return mViewButton->IsMouseOver() || mBackButton->IsMouseOver() || mFinishedButton->IsMouseOver() ||
         mAvatarBackButton->IsMouseOver() || mNewZombatarButton->IsMouseOver() || mNextButton->IsMouseOver() ||
         mPrevButton->IsMouseOver() || mDeleteZombatarButton->IsMouseOver() || mPrevPageButton->IsMouseOver() ||
         mNextPageButton->IsMouseOver() || IsAnyPageButtonHovered();
}

bool ZombatarWidget::IsAnyPickerHovered() {
  if (mState != ZombatarState::STATE_AVATAR_CREATION) {
    return false;
  }

  if (FindHoveredSlot(GetPageItemIndex(mPage)) != -1) {
    return true;
  }

  return CanColorSelectedItem() && FindHoveredColor(GetPageColorIndex(mPage)) != -1;
}

void ZombatarWidget::ResetPortrait() {
  mZombatar.mSkinColor = 0;
  mZombatar.mClothes = -1;
  mZombatar.mClothesColor = 17;
  mZombatar.mTidbits = -1;
  mZombatar.mTidbitsColor = 17;
  mZombatar.mAccessories = -1;
  mZombatar.mAccessoriesColor = 17;
  mZombatar.mFacialHair = -1;
  mZombatar.mFacialHairColor = 17;
  mZombatar.mHair = -1;
  mZombatar.mHairColor = 17;
  mZombatar.mEyewear = -1;
  mZombatar.mEyewearColor = 17;
  mZombatar.mHat = -1;
  mZombatar.mHatColor = 17;
  mZombatar.mBackdrop = 4;
  mZombatar.mBackdropColor = 17;
}

void ZombatarWidget::DeleteCurrentZombatar() {
  if (mApp->mPlayerInfo == nullptr || mApp->mPlayerInfo->mNumZombatars <= 0 ||
      mApp->mPlayerInfo->mNumZombatars > MAX_NUM_ZOMBATARS || mApp->mPlayerInfo->mZombatarIndex < 0 ||
      mApp->mPlayerInfo->mZombatarIndex >= mApp->mPlayerInfo->mNumZombatars) {
    return;
  }

  for (int i = mApp->mPlayerInfo->mZombatarIndex; i < mApp->mPlayerInfo->mNumZombatars - 1; i++) {
    mApp->mPlayerInfo->mZombatars[i] = mApp->mPlayerInfo->mZombatars[i + 1];
  }
  mApp->mPlayerInfo->mNumZombatars--;
  if (mApp->mPlayerInfo->mZombatarIndex >= mApp->mPlayerInfo->mNumZombatars) {
    mApp->mPlayerInfo->mZombatarIndex = mApp->mPlayerInfo->mNumZombatars - 1;
  }
  if (mApp->mPlayerInfo->mNumZombatars == 0) {
    ChangeState(ZombatarState::STATE_AVATAR_CREATION);
    ChangePage(ZombatarPage::PAGE_SKIN);
    ResetPortrait();
  }
}

void ZombatarWidget::MouseDown(int x, int y, int theClickCount) {
}

void ZombatarWidget::MouseUp(int /*x*/, int /*y*/, int /*theClickCount*/) {
  ClickButtons();

  // A page button may just have changed the page: the new one gets the same click
  if (mState == ZombatarState::STATE_AVATAR_CREATION) {
    ClickItemSlots();
    ClickColors();
  }
}

void ZombatarWidget::ClickButtons() {
  if (mBackButton->IsMouseOver()) {
    LeaveForMainMenu();
  } else if (mNextButton->IsMouseOver()) {
    ShowPortrait(1);
  } else if (mPrevButton->IsMouseOver()) {
    ShowPortrait(-1);
  } else if (mNextPageButton->IsMouseOver()) {
    ShowSubPage(1);
  } else if (mPrevPageButton->IsMouseOver()) {
    ShowSubPage(-1);
  } else if (mDeleteZombatarButton->IsMouseOver()) {
    AskToDeleteZombatar();
  } else if (mViewButton->IsMouseOver()) {
    ChangeState(ZombatarState::STATE_AVATAR_LIST);
  } else if (mAvatarBackButton->IsMouseOver()) {
    ChangeState(ZombatarState::STATE_AVATAR_TRANSITION);
  } else if (mNewZombatarButton->IsMouseOver()) {
    ChangeState(ZombatarState::STATE_AVATAR_CREATION);
    ChangePage(ZombatarPage::PAGE_SKIN);
    ResetPortrait();
  } else if (mFinishedButton->IsMouseOver()) {
    ClickFinished();
  } else {
    ClickPageButtons();
  }
}

void ZombatarWidget::ClickPageButtons() {
  for (ZombatarPage const aPage : EnumRange(ZombatarPage::PAGE_SKIN, ZombatarPage::NUM_ZOMBATAR_PAGES)) {
    if (mPageButtons[aPage]->IsMouseOver()) {
      ChangePage(aPage);
      return;
    }
  }
}

void ZombatarWidget::LeaveForMainMenu() {
  mApp->mGameSelector->SlideTo(0, 0);
  mWidgetManager->SetFocus(mApp->mGameSelector.get());
  ResetPortrait();
  mZombie->mCosmetics.ResetZombatar(*mZombie);
  ChangePage(ZombatarPage::PAGE_SKIN);
  if (mApp->mPlayerInfo->mNumZombatars <= 0) {
    ChangeState(ZombatarState::STATE_AVATAR_CREATION);
  } else {
    ChangeState(ZombatarState::STATE_AVATAR_LIST);
  }
}

void ZombatarWidget::ShowPortrait(int theIndexDelta) {
  PlayerInfo &aPlayerInfo = *mApp->mPlayerInfo;
  int const aNewIndex = aPlayerInfo.mZombatarIndex + theIndexDelta;
  if (aNewIndex >= 0 && aNewIndex < aPlayerInfo.mNumZombatars) {
    aPlayerInfo.mZombatarIndex = aNewIndex;
  }
  UpdatePortraitButtons();
}

void ZombatarWidget::ShowSubPage(int theSubPageDelta) {
  mSubPage = std::clamp(mSubPage + theSubPageDelta, 0, mMaxSubPages);
  UpdateSubPageButtons();
}

void ZombatarWidget::AskToDeleteZombatar() {
  mApp->ShowConfirmation("[ZOMBATAR_DELETE_HEADER]", "[ZOMBATAR_DELETE_BODY]", "[ZOMBATAR_DELETE_BUTTON]",
                         "[BUTTON_CANCEL]", [anApp = mApp, this] {
                           if (anApp->mGameSelector && anApp->mGameSelector->mZombatarWidget.get() == this) {
                             DeleteCurrentZombatar();
                           }
                         });
}

void ZombatarWidget::ClickFinished() {
  if (mState == ZombatarState::STATE_AVATAR_CREATION) {
    ChangeState(ZombatarState::STATE_CONFIRM_TRANSITION);
  } else if (mState == ZombatarState::STATE_CONFIRM) {
    SaveNewZombatar();
    ExportPortrait();

    ResetPortrait();
    mZombie->mCosmetics.ResetZombatar(*mZombie);
    ChangeState(ZombatarState::STATE_AVATAR_LIST);
  }
}

void ZombatarWidget::SaveNewZombatar() const {
  PlayerInfo &aPlayerInfo = *mApp->mPlayerInfo;
  if (aPlayerInfo.mNumZombatars >= MAX_NUM_ZOMBATARS) {
    return;
  }

  aPlayerInfo.mNumZombatars++;
  aPlayerInfo.mZombatarIndex = aPlayerInfo.mNumZombatars - 1;
  aPlayerInfo.mZombatars[aPlayerInfo.mZombatarIndex] = mZombatar;
}

void ZombatarWidget::ExportPortrait() {
  if (!mApp->mRenderer || Sexy::IMAGE_ZOMBATAR_BACKGROUND_BLANK->mWidth <= 0 ||
      Sexy::IMAGE_ZOMBATAR_BACKGROUND_BLANK->mHeight <= 0) {
    return;
  }

  std::unique_ptr<Image> anExportImage = std::make_unique<Image>(mApp);

  const int aWidth = IMAGE_ZOMBATAR_BACKGROUND_BLANK->mWidth;
  const int aHeight = IMAGE_ZOMBATAR_BACKGROUND_BLANK->mHeight;
  anExportImage->Create(aWidth, aHeight);

  Graphics aGraphics(anExportImage.get());
  DrawCurrentPortrait(&aGraphics, 0, 0);

  const auto aBitsCount = static_cast<std::size_t>(aWidth) * static_cast<std::size_t>(aHeight);
  ImageLib::WriteImage(std::format("Zombatar_{}", mApp->mPlayerInfo->mNumZombatars),
                       {aWidth, aHeight, 4, std::span(anExportImage->GetBits(), aBitsCount)},
                       ".png");
}

void ZombatarWidget::ClickItemSlots() {
  int const aSlot = FindHoveredSlot();
  if (aSlot == -1) {
    return;
  }

  bool const aIsNoneSlot = aSlot == GetItemCount(mPage);
  // Only pages with items have slots
  mZombatar.*PAGE_DEFINITIONS[mPage].mItem = aIsNoneSlot ? -1 : aSlot + mSubPage * FACIAL_HAIRS_ON_FIRST_SUBPAGE;
  mZombie->mCosmetics.UpdateZombatar(*mZombie, mZombatar);
}

void ZombatarWidget::ClickColors() {
  if (!CanColorSelectedItem()) {
    return;
  }

  int const aColor = FindHoveredColor();
  if (aColor == -1) {
    return;
  }

  mZombatar.*PAGE_DEFINITIONS[mPage].mColor = aColor;
  mZombie->mCosmetics.UpdateZombatar(*mZombie, mZombatar);
}
