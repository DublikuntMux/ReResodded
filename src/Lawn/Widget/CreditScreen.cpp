#include "Widget/CreditScreen.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <format>
#include <memory>
#include <numbers>
#include <span>
#include <string>

#include <SDL3/SDL_timer.h>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Graphics/PoolEffect.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/TriVertex.hpp"
#include "StringCompare.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"

using namespace Sexy;

namespace {
// Where the lawn images are when the board is in the middle of the screen
constexpr float BACKDROP_X = -BOARD_OFFSET - WIDE_SCREEN_SIDE;

auto gCreditsTiming = std::to_array<CreditsTiming>({
    {128.5f, CreditWordType::WORD_AW, 0, CreditBrainType::BRAIN_OFF},
    {133.0f, CreditWordType::WORD_OH, 0, CreditBrainType::BRAIN_OFF},
    {136.5f, CreditWordType::WORD_EE, 0, CreditBrainType::BRAIN_OFF},
    {140.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {141.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_NEXT_WORD},
    {143.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {145.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {149.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {153.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {155.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {159.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {163.0f, CreditWordType::WORD_AW, 619, CreditBrainType::BRAIN_NEXT_WORD},
    {171.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {172.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {173.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_FAST_ON},
    {175.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {177.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {181.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {185.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {187.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {191.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {193.0f, CreditWordType::WORD_AW, 619, CreditBrainType::BRAIN_NEXT_WORD},
    {199.0f, CreditWordType::WORD_AA, 0, CreditBrainType::BRAIN_FLY_OFF},
    {203.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {205.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_FLY_ON},
    {207.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {209.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {213.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {217.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {219.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {223.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {227.0f, CreditWordType::WORD_AW, 619, CreditBrainType::BRAIN_NEXT_WORD},
    {231.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {234.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {235.0f, CreditWordType::WORD_EE, 150, CreditBrainType::BRAIN_FAST_ON},
    {237.0f, CreditWordType::WORD_OH, 220, CreditBrainType::BRAIN_NEXT_WORD},
    {239.0f, CreditWordType::WORD_AW, 307, CreditBrainType::BRAIN_NEXT_WORD},
    {241.0f, CreditWordType::WORD_AW, 390, CreditBrainType::BRAIN_NEXT_WORD},
    {245.0f, CreditWordType::WORD_EE, 452, CreditBrainType::BRAIN_NEXT_WORD},
    {249.0f, CreditWordType::WORD_AW, 512, CreditBrainType::BRAIN_NEXT_WORD},
    {251.0f, CreditWordType::WORD_AW, 573, CreditBrainType::BRAIN_NEXT_WORD},
    {255.0f, CreditWordType::WORD_AW, 630, CreditBrainType::BRAIN_NEXT_WORD},
    {257.0f, CreditWordType::WORD_AW, 656, CreditBrainType::BRAIN_NEXT_WORD},
    {261.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {262.0f, CreditWordType::WORD_AA, 0, CreditBrainType::BRAIN_OFF},
    {266.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {266.5f, CreditWordType::WORD_AW, 96, CreditBrainType::BRAIN_FAST_ON},
    {268.5f, CreditWordType::WORD_OH, 154, CreditBrainType::BRAIN_NEXT_WORD},
    {270.5f, CreditWordType::WORD_OH, 244, CreditBrainType::BRAIN_NEXT_WORD},
    {272.5f, CreditWordType::WORD_AW, 329, CreditBrainType::BRAIN_NEXT_WORD},
    {276.5f, CreditWordType::WORD_AW, 419, CreditBrainType::BRAIN_NEXT_WORD},
    {279.5f, CreditWordType::WORD_AW, 506, CreditBrainType::BRAIN_NEXT_WORD},
    {281.5f, CreditWordType::WORD_AW, 597, CreditBrainType::BRAIN_NEXT_WORD},
    {284.5f, CreditWordType::WORD_AW, 671, CreditBrainType::BRAIN_NEXT_WORD},
    {286.5f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {287.0f, CreditWordType::WORD_OH, 48, CreditBrainType::BRAIN_FAST_ON},
    {288.0f, CreditWordType::WORD_AW, 125, CreditBrainType::BRAIN_NEXT_WORD},
    {290.0f, CreditWordType::WORD_OH, 193, CreditBrainType::BRAIN_NEXT_WORD},
    {291.0f, CreditWordType::WORD_EE, 254, CreditBrainType::BRAIN_NEXT_WORD},
    {294.5f, CreditWordType::WORD_AW, 318, CreditBrainType::BRAIN_NEXT_WORD},
    {295.0f, CreditWordType::WORD_AW, 375, CreditBrainType::BRAIN_NEXT_WORD},
    {296.0f, CreditWordType::WORD_AW, 438, CreditBrainType::BRAIN_NEXT_WORD},
    {297.0f, CreditWordType::WORD_AW, 480, CreditBrainType::BRAIN_NEXT_WORD},
    {299.0f, CreditWordType::WORD_AW, 556, CreditBrainType::BRAIN_NEXT_WORD},
    {301.0f, CreditWordType::WORD_AW, 619, CreditBrainType::BRAIN_NEXT_WORD},
    {303.0f, CreditWordType::WORD_AW, 675, CreditBrainType::BRAIN_NEXT_WORD},
    {305.0f, CreditWordType::WORD_AW, 744, CreditBrainType::BRAIN_NEXT_WORD},
    {307.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {309.5f, CreditWordType::WORD_OFF, 207, CreditBrainType::BRAIN_FLY_ON},
    {310.5f, CreditWordType::WORD_OFF, 287, CreditBrainType::BRAIN_NEXT_WORD},
    {311.5f, CreditWordType::WORD_OFF, 365, CreditBrainType::BRAIN_NEXT_WORD},
    {313.5f, CreditWordType::WORD_OFF, 435, CreditBrainType::BRAIN_NEXT_WORD},
    {315.5f, CreditWordType::WORD_OFF, 518, CreditBrainType::BRAIN_NEXT_WORD},
    {317.5f, CreditWordType::WORD_OFF, 603, CreditBrainType::BRAIN_NEXT_WORD},
    {318.5f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FAST_OFF},
    {319.5f, CreditWordType::WORD_OFF, 198, CreditBrainType::BRAIN_FAST_ON},
    {320.5f, CreditWordType::WORD_OFF, 264, CreditBrainType::BRAIN_NEXT_WORD},
    {322.5f, CreditWordType::WORD_OFF, 335, CreditBrainType::BRAIN_NEXT_WORD},
    {323.5f, CreditWordType::WORD_OFF, 411, CreditBrainType::BRAIN_NEXT_WORD},
    {324.5f, CreditWordType::WORD_OFF, 474, CreditBrainType::BRAIN_NEXT_WORD},
    {326.5f, CreditWordType::WORD_OFF, 527, CreditBrainType::BRAIN_NEXT_WORD},
    {328.5f, CreditWordType::WORD_OFF, 595, CreditBrainType::BRAIN_NEXT_WORD},
    {332.5f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {337.5f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {339.5f, CreditWordType::WORD_AW, 190, CreditBrainType::BRAIN_FLY_ON},
    {340.5f, CreditWordType::WORD_AW, 260, CreditBrainType::BRAIN_NEXT_WORD},
    {342.5f, CreditWordType::WORD_AA, 314, CreditBrainType::BRAIN_NEXT_WORD},
    {344.5f, CreditWordType::WORD_AW, 364, CreditBrainType::BRAIN_NEXT_WORD},
    {347.5f, CreditWordType::WORD_AW, 426, CreditBrainType::BRAIN_NEXT_WORD},
    {349.5f, CreditWordType::WORD_OH, 474, CreditBrainType::BRAIN_NEXT_WORD},
    {350.5f, CreditWordType::WORD_AW, 538, CreditBrainType::BRAIN_NEXT_WORD},
    {352.5f, CreditWordType::WORD_EE, 606, CreditBrainType::BRAIN_NEXT_WORD},
    {353.5f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FAST_OFF},
    {354.5f, CreditWordType::WORD_EE, 187, CreditBrainType::BRAIN_FAST_ON},
    {356.5f, CreditWordType::WORD_AW, 242, CreditBrainType::BRAIN_NEXT_WORD},
    {358.5f, CreditWordType::WORD_OH, 280, CreditBrainType::BRAIN_NEXT_WORD},
    {359.5f, CreditWordType::WORD_AW, 340, CreditBrainType::BRAIN_NEXT_WORD},
    {360.5f, CreditWordType::WORD_AW, 394, CreditBrainType::BRAIN_NEXT_WORD},
    {361.5f, CreditWordType::WORD_EE, 439, CreditBrainType::BRAIN_NEXT_WORD},
    {363.5f, CreditWordType::WORD_AW, 500, CreditBrainType::BRAIN_NEXT_WORD},
    {364.5f, CreditWordType::WORD_AW, 550, CreditBrainType::BRAIN_NEXT_WORD},
    {366.5f, CreditWordType::WORD_EE, 606, CreditBrainType::BRAIN_NEXT_WORD},
    {369.5f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {371.5f, CreditWordType::WORD_OFF, 200, CreditBrainType::BRAIN_FLY_ON},
    {372.5f, CreditWordType::WORD_OH, 258, CreditBrainType::BRAIN_NEXT_WORD},
    {374.5f, CreditWordType::WORD_OFF, 332, CreditBrainType::BRAIN_NEXT_WORD},
    {376.5f, CreditWordType::WORD_OFF, 416, CreditBrainType::BRAIN_NEXT_WORD},
    {378.5f, CreditWordType::WORD_OFF, 494, CreditBrainType::BRAIN_NEXT_WORD},
    {380.5f, CreditWordType::WORD_OFF, 576, CreditBrainType::BRAIN_NEXT_WORD},
    {381.5f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FAST_OFF},
    {382.5f, CreditWordType::WORD_OFF, 255, CreditBrainType::BRAIN_FAST_ON},
    {384.5f, CreditWordType::WORD_OFF, 322, CreditBrainType::BRAIN_NEXT_WORD},
    {386.5f, CreditWordType::WORD_OFF, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {388.5f, CreditWordType::WORD_OFF, 474, CreditBrainType::BRAIN_NEXT_WORD},
    {390.5f, CreditWordType::WORD_OFF, 533, CreditBrainType::BRAIN_NEXT_WORD},
    {394.5f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {522.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {523.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_FAST_ON},
    {525.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {527.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {531.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {535.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {537.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {541.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {545.0f, CreditWordType::WORD_AW, 619, CreditBrainType::BRAIN_NEXT_WORD},
    {549.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {554.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {555.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_FAST_ON},
    {557.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {559.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {563.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {567.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {569.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {573.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {575.0f, CreditWordType::WORD_AW, 619, CreditBrainType::BRAIN_NEXT_WORD},
    {581.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {582.0f, CreditWordType::WORD_AA, 0, CreditBrainType::BRAIN_OFF},
    {586.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {587.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_FAST_ON},
    {589.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {591.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {595.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {599.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {601.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {605.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {609.0f, CreditWordType::WORD_AW, 619, CreditBrainType::BRAIN_NEXT_WORD},
    {613.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {616.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {617.0f, CreditWordType::WORD_EE, 150, CreditBrainType::BRAIN_FAST_ON},
    {619.0f, CreditWordType::WORD_OH, 220, CreditBrainType::BRAIN_NEXT_WORD},
    {621.0f, CreditWordType::WORD_AW, 307, CreditBrainType::BRAIN_NEXT_WORD},
    {623.0f, CreditWordType::WORD_AW, 390, CreditBrainType::BRAIN_NEXT_WORD},
    {627.0f, CreditWordType::WORD_EE, 452, CreditBrainType::BRAIN_NEXT_WORD},
    {631.0f, CreditWordType::WORD_AW, 512, CreditBrainType::BRAIN_NEXT_WORD},
    {633.0f, CreditWordType::WORD_AW, 573, CreditBrainType::BRAIN_NEXT_WORD},
    {637.0f, CreditWordType::WORD_AW, 630, CreditBrainType::BRAIN_NEXT_WORD},
    {639.0f, CreditWordType::WORD_AW, 656, CreditBrainType::BRAIN_NEXT_WORD},
    {643.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {644.0f, CreditWordType::WORD_AA, 0, CreditBrainType::BRAIN_OFF},
    {648.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {649.0f, CreditWordType::WORD_AA, 196, CreditBrainType::BRAIN_FAST_ON},
    {651.0f, CreditWordType::WORD_EE, 247, CreditBrainType::BRAIN_NEXT_WORD},
    {653.0f, CreditWordType::WORD_AW, 299, CreditBrainType::BRAIN_NEXT_WORD},
    {655.0f, CreditWordType::WORD_AW, 371, CreditBrainType::BRAIN_NEXT_WORD},
    {658.0f, CreditWordType::WORD_OH, 443, CreditBrainType::BRAIN_NEXT_WORD},
    {659.0f, CreditWordType::WORD_EE, 475, CreditBrainType::BRAIN_NEXT_WORD},
    {661.0f, CreditWordType::WORD_AW, 512, CreditBrainType::BRAIN_NEXT_WORD},
    {662.0f, CreditWordType::WORD_AA, 544, CreditBrainType::BRAIN_NEXT_WORD},
    {664.0f, CreditWordType::WORD_OH, 573, CreditBrainType::BRAIN_NEXT_WORD},
    {667.0f, CreditWordType::WORD_AA, 610, CreditBrainType::BRAIN_NEXT_WORD},
    {669.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FAST_OFF},
    {670.0f, CreditWordType::WORD_OFF, 48, CreditBrainType::BRAIN_FAST_ON},
    {671.0f, CreditWordType::WORD_OFF, 110, CreditBrainType::BRAIN_NEXT_WORD},
    {673.0f, CreditWordType::WORD_OFF, 185, CreditBrainType::BRAIN_NEXT_WORD},
    {674.0f, CreditWordType::WORD_OFF, 262, CreditBrainType::BRAIN_NEXT_WORD},
    {676.0f, CreditWordType::WORD_OFF, 317, CreditBrainType::BRAIN_NEXT_WORD},
    {677.0f, CreditWordType::WORD_OFF, 357, CreditBrainType::BRAIN_NEXT_WORD},
    {678.0f, CreditWordType::WORD_OFF, 417, CreditBrainType::BRAIN_NEXT_WORD},
    {679.0f, CreditWordType::WORD_OFF, 491, CreditBrainType::BRAIN_NEXT_WORD},
    {682.0f, CreditWordType::WORD_OFF, 558, CreditBrainType::BRAIN_NEXT_WORD},
    {685.0f, CreditWordType::WORD_OFF, 628, CreditBrainType::BRAIN_NEXT_WORD},
    {687.0f, CreditWordType::WORD_OFF, 720, CreditBrainType::BRAIN_NEXT_WORD},
    {689.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {690.0f, CreditWordType::WORD_OFF, 172, CreditBrainType::BRAIN_FAST_ON},
    {692.0f, CreditWordType::WORD_OFF, 263, CreditBrainType::BRAIN_NEXT_WORD},
    {694.0f, CreditWordType::WORD_OFF, 346, CreditBrainType::BRAIN_NEXT_WORD},
    {696.0f, CreditWordType::WORD_OFF, 423, CreditBrainType::BRAIN_NEXT_WORD},
    {698.0f, CreditWordType::WORD_OFF, 480, CreditBrainType::BRAIN_NEXT_WORD},
    {700.0f, CreditWordType::WORD_OFF, 536, CreditBrainType::BRAIN_NEXT_WORD},
    {702.0f, CreditWordType::WORD_OFF, 583, CreditBrainType::BRAIN_NEXT_WORD},
    {705.0f, CreditWordType::WORD_OFF, 633, CreditBrainType::BRAIN_NEXT_WORD},
    {708.0f, CreditWordType::WORD_OFF, 668, CreditBrainType::BRAIN_NEXT_WORD},
    {712.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {719.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {720.0f, CreditWordType::WORD_OFF, 182, CreditBrainType::BRAIN_FAST_ON},
    {722.0f, CreditWordType::WORD_OFF, 267, CreditBrainType::BRAIN_NEXT_WORD},
    {724.0f, CreditWordType::WORD_OFF, 331, CreditBrainType::BRAIN_NEXT_WORD},
    {726.0f, CreditWordType::WORD_OFF, 371, CreditBrainType::BRAIN_NEXT_WORD},
    {729.0f, CreditWordType::WORD_OFF, 434, CreditBrainType::BRAIN_NEXT_WORD},
    {731.0f, CreditWordType::WORD_OFF, 486, CreditBrainType::BRAIN_NEXT_WORD},
    {732.0f, CreditWordType::WORD_OFF, 562, CreditBrainType::BRAIN_NEXT_WORD},
    {734.0f, CreditWordType::WORD_OFF, 617, CreditBrainType::BRAIN_NEXT_WORD},
    {735.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FAST_OFF},
    {736.0f, CreditWordType::WORD_AW, 148, CreditBrainType::BRAIN_FAST_ON},
    {738.0f, CreditWordType::WORD_AW, 211, CreditBrainType::BRAIN_NEXT_WORD},
    {740.0f, CreditWordType::WORD_EE, 298, CreditBrainType::BRAIN_NEXT_WORD},
    {742.0f, CreditWordType::WORD_OH, 367, CreditBrainType::BRAIN_NEXT_WORD},
    {744.0f, CreditWordType::WORD_AW, 440, CreditBrainType::BRAIN_NEXT_WORD},
    {746.0f, CreditWordType::WORD_OH, 506, CreditBrainType::BRAIN_NEXT_WORD},
    {747.0f, CreditWordType::WORD_AW, 533, CreditBrainType::BRAIN_NEXT_WORD},
    {748.0f, CreditWordType::WORD_AW, 601, CreditBrainType::BRAIN_NEXT_WORD},
    {749.0f, CreditWordType::WORD_AW, 645, CreditBrainType::BRAIN_NEXT_WORD},
    {750.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FAST_OFF},
    {753.0f, CreditWordType::WORD_OFF, 123, CreditBrainType::BRAIN_FLY_ON},
    {755.0f, CreditWordType::WORD_OFF, 195, CreditBrainType::BRAIN_NEXT_WORD},
    {757.0f, CreditWordType::WORD_OFF, 255, CreditBrainType::BRAIN_NEXT_WORD},
    {759.0f, CreditWordType::WORD_OFF, 312, CreditBrainType::BRAIN_NEXT_WORD},
    {761.0f, CreditWordType::WORD_OFF, 378, CreditBrainType::BRAIN_NEXT_WORD},
    {763.0f, CreditWordType::WORD_OFF, 443, CreditBrainType::BRAIN_NEXT_WORD},
    {765.0f, CreditWordType::WORD_OFF, 516, CreditBrainType::BRAIN_NEXT_WORD},
    {767.0f, CreditWordType::WORD_OFF, 563, CreditBrainType::BRAIN_NEXT_WORD},
    {770.0f, CreditWordType::WORD_OFF, 588, CreditBrainType::BRAIN_NEXT_WORD},
    {773.0f, CreditWordType::WORD_OFF, 657, CreditBrainType::BRAIN_NEXT_WORD},
    {777.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {907.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {908.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_FAST_ON},
    {910.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {912.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {916.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {920.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {922.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {926.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {930.0f, CreditWordType::WORD_AW, 616, CreditBrainType::BRAIN_NEXT_WORD},
    {934.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {939.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {940.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_FAST_ON},
    {942.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {944.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {948.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {952.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {954.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {958.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {960.0f, CreditWordType::WORD_AW, 616, CreditBrainType::BRAIN_NEXT_WORD},
    {966.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {967.0f, CreditWordType::WORD_AA, 0, CreditBrainType::BRAIN_OFF},
    {971.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {972.0f, CreditWordType::WORD_AW, 214, CreditBrainType::BRAIN_FAST_ON},
    {974.0f, CreditWordType::WORD_AW, 297, CreditBrainType::BRAIN_NEXT_WORD},
    {976.0f, CreditWordType::WORD_AW, 348, CreditBrainType::BRAIN_NEXT_WORD},
    {980.0f, CreditWordType::WORD_EE, 400, CreditBrainType::BRAIN_NEXT_WORD},
    {984.0f, CreditWordType::WORD_AW, 455, CreditBrainType::BRAIN_NEXT_WORD},
    {986.0f, CreditWordType::WORD_OH, 523, CreditBrainType::BRAIN_NEXT_WORD},
    {990.0f, CreditWordType::WORD_AW, 593, CreditBrainType::BRAIN_NEXT_WORD},
    {994.0f, CreditWordType::WORD_AW, 616, CreditBrainType::BRAIN_NEXT_WORD},
    {998.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {1001.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
    {1002.0f, CreditWordType::WORD_EE, 150, CreditBrainType::BRAIN_FAST_ON},
    {1004.0f, CreditWordType::WORD_OH, 220, CreditBrainType::BRAIN_NEXT_WORD},
    {1006.0f, CreditWordType::WORD_AW, 307, CreditBrainType::BRAIN_NEXT_WORD},
    {1008.0f, CreditWordType::WORD_AW, 390, CreditBrainType::BRAIN_NEXT_WORD},
    {1012.0f, CreditWordType::WORD_EE, 452, CreditBrainType::BRAIN_NEXT_WORD},
    {1016.0f, CreditWordType::WORD_AW, 512, CreditBrainType::BRAIN_NEXT_WORD},
    {1018.0f, CreditWordType::WORD_AW, 573, CreditBrainType::BRAIN_NEXT_WORD},
    {1022.0f, CreditWordType::WORD_AW, 630, CreditBrainType::BRAIN_NEXT_WORD},
    {1024.0f, CreditWordType::WORD_AW, 656, CreditBrainType::BRAIN_NEXT_WORD},
    {1028.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_FLY_OFF},
    {1029.0f, CreditWordType::WORD_AA, 0, CreditBrainType::BRAIN_OFF},
    {1033.0f, CreditWordType::WORD_OFF, 0, CreditBrainType::BRAIN_OFF},
});
constexpr int CREDITS_TIMING_COUNT = static_cast<int>(gCreditsTiming.size());

// When the strobe light flashes, in frames of the phase's animation
constexpr auto MAIN1_STROBE_FRAMES = std::to_array<float>({128.0f, 130.0f, 132.0f, 134.0f, 136.0f, 138.0f, 140.0f, 142.0f});
constexpr auto MAIN2_STROBE_FRAMES = std::to_array<float>({
    111.5f,
    115.5f,
    119.5f,
    121.5f,
    123.5f,
    125.5f,
    127.5f,
    131.5f,
    135.5f,
    139.5f,
    143.5f,
    147.5f,
    151.5f,
    155.5f,
    159.5f,
    163.5f,
    167.5f,
    171.5f,
    175.5f,
    179.5f,
    183.5f,
    187.5f,
    191.5f,
    195.5f,
    199.5f,
    203.5f,
    207.5f,
    211.5f,
    215.5f,
    219.5f,
    223.5f,
    227.5f,
    231.5f,
    235.5f,
    239.5f,
    243.5f,
});
constexpr auto MAIN3_STROBE_FRAMES = std::to_array<float>({111.0f, 115.0f, 119.0f, 121.0f, 123.0f, 219.0f, 223.0f, 227.0f, 231.0f, 235.0f, 239.0f, 243.0f, 247.0f});
} // namespace

CreditsOverlay::CreditsOverlay(CreditScreen *theCreditScreen) : mParent(theCreditScreen) {
  mMouseVisible = false;
  mHasAlpha = true;
}

void CreditsOverlay::Draw(Graphics *g) {
  mParent->DrawOverlay(g);
}

CreditScreen::CreditScreen(LawnApp *theApp) : mApp(theApp), mOriginalMusicVolume(theApp->mMusicVolume) {
  mClip = false;

  mApp->mEffectSystem->EffectSystemFreeAll();
  mApp->mMusic->StopAllMusic();
  TodLoadResources("DelayLoad_Credits");

  mMainMenuButton = MakeButton(CreditScreen::CREDITS_BUTTON_MAIN_MENU, this, "[CREDITS_MAIN_MENU_BUTTON]");
  mMainMenuButton->Resize(298, 554, 209, 46);
  mMainMenuButton->SetVisible(false);

  mReplayButton = MakeNewButton(CreditScreen::CREDITS_BUTTON_REPLAY, this, "[CREDITS_REPLAY_BUTTON]",
                                FONT_HOUSEOFTERROR16, IMAGE_CREDITS_PLAYBUTTON, nullptr, nullptr);
  mReplayButton->mTextDownOffsetX = 1;
  mReplayButton->mTextDownOffsetY = 1;
  mReplayButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 255, 255);
  mReplayButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(213, 159, 43);
  mReplayButton->Resize(10, 530, 125, 65);
  mReplayButton->SetVisible(false);
  mReplayButton->mTextOffsetX = 33;
  mReplayButton->mTextOffsetY = -5;

  mOverlayWidget = std::make_unique<CreditsOverlay>(this);
  mOverlayWidget->Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

  if (mApp->mMusicVolume < 0.1) {
    mApp->SetMusicVolume(0.85);
  }
}

CreditScreen::~CreditScreen() {
  mApp->SetMusicVolume(mOriginalMusicVolume);
}

void CreditScreen::AddedToManager(WidgetManager *theWidgetManager) {
  Widget::AddedToManager(theWidgetManager);
  AddWidget(mMainMenuButton.get());
  AddWidget(mReplayButton.get());
  AddWidget(mOverlayWidget.get());
}

void CreditScreen::RemovedFromManager(WidgetManager *theWidgetManager) {
  Widget::RemovedFromManager(theWidgetManager);
  RemoveWidget(mMainMenuButton.get());
  RemoveWidget(mReplayButton.get());
  RemoveWidget(mOverlayWidget.get());
}

static constexpr auto CREDITS_REANIMS = std::to_array<ReanimationType>({
    ReanimationType::REANIM_CREDITS_MAIN,
    ReanimationType::REANIM_CREDITS_MAIN2,
    ReanimationType::REANIM_CREDITS_MAIN3,
    ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE,
    ReanimationType::REANIM_CREDITS_BIGBRAIN,
    ReanimationType::REANIM_CREDITS_FLOWER_PETALS,
    ReanimationType::REANIM_CREDITS_INFANTRY,
    ReanimationType::REANIM_CREDITS_STAGE,
    ReanimationType::REANIM_CREDITS_THROAT,
    ReanimationType::REANIM_SUNFLOWER,
    ReanimationType::REANIM_SUN,
    ReanimationType::REANIM_CREDITS_CRAZYDAVE,
    ReanimationType::REANIM_ZOMBIE,
    ReanimationType::REANIM_DIGGER,
    ReanimationType::REANIM_ZOMBIE_FOOTBALL,
    ReanimationType::REANIM_ZOMBIE_CREDITS_CONEHEAD,
    ReanimationType::REANIM_ZOMBIE_CREDITS_SCREEN_DOOR,
    ReanimationType::REANIM_CREDITS_ZOMBIEARMY1,
    ReanimationType::REANIM_CREDITS_ZOMBIEARMY2,
    ReanimationType::REANIM_CREDITS_TOMBSTONES,
    ReanimationType::REANIM_CREDITS_SOLARPOWER,
    ReanimationType::REANIM_CREDITS_ANYHOUR,
    ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD,
    ReanimationType::REANIM_CREDITS_DISCOLIGHTS,
    ReanimationType::REANIM_CREDITS_BOSSDANCE,
    ReanimationType::REANIM_TALLNUT,
    ReanimationType::REANIM_SNOWPEA,
    ReanimationType::REANIM_PEASHOOTER,
    ReanimationType::REANIM_REPEATER,
    ReanimationType::REANIM_KERNELPULT,
    ReanimationType::REANIM_WALLNUT,
    ReanimationType::REANIM_FUMESHROOM,
    ReanimationType::REANIM_PUFFSHROOM,
    ReanimationType::REANIM_SUNSHROOM,
});

namespace {
void SetWordsFont(ReanimatorDefinition const &theDefinition) {
  for (int aTrackIndex = 0; aTrackIndex < theDefinition.mTrackCount; aTrackIndex++) {
    ReanimatorTrack const *aTrack = &theDefinition.mTracks[aTrackIndex];
    if (strcmp(aTrack->mName, "Words") != 0 && strcmp(aTrack->mName, "Words2") != 0) {
      continue;
    }

    for (int aTransIndex = 0; aTransIndex < aTrack->mTransformCount && aTransIndex < 124; aTransIndex++) {
      aTrack->mTransforms[aTransIndex].mFont = FONT_BRIANNETOD32BLACK;
    }
  }
}

void SetBubbleTextFont(ReanimatorDefinition const &theDefinition) {
  for (int aTrackIndex = 0; aTrackIndex < theDefinition.mTrackCount; aTrackIndex++) {
    ReanimatorTrack const *aTrack = &theDefinition.mTracks[aTrackIndex];
    for (int aTransIndex = 0; aTransIndex < aTrack->mTransformCount; aTransIndex++) {
      ReanimatorTransform &aTrans = aTrack->mTransforms[aTransIndex];
      if (aTrans.mFont) {
        aTrans.mFont = FONT_BRIANNETOD32BLACK;
      }
    }
  }
}
} // namespace

void CreditScreen::PreLoadCredits() {
  mPreloaded = true;
  mApp->mMusic->MusicLoadCreditsSong();
  TodLoadResources("DelayLoad_Background1");
  TodLoadResources("DelayLoad_Background2");
  TodLoadResources("DelayLoad_Background3");
  TodLoadResources("DelayLoad_Background4");
  TodLoadResources("DelayLoad_Background5");
  TodLoadResources("DelayLoad_Background6");

  for (ReanimationType const aReanimType : CREDITS_REANIMS) {
    ReanimatorEnsureDefinitionLoaded(aReanimType, true);
    ReanimationPreload(aReanimType);
  }

  SetWordsFont(gReanimatorDefArray[static_cast<int>(ReanimationType::REANIM_CREDITS_MAIN2)]);
  SetWordsFont(gReanimatorDefArray[static_cast<int>(ReanimationType::REANIM_CREDITS_MAIN3)]);
  SetBubbleTextFont(gReanimatorDefArray[static_cast<int>(ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD)]);
}

void CreditScreen::GetTiming(CreditsTiming **theBeforeTiming, CreditsTiming **theAfterTiming, float *theFraction) const {
  Reanimation const *aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
  float aFrameCount = aCreditsReanim->mDefinition->mTracks->mTransformCount * aCreditsReanim->mAnimTime - 1.0f;
  if (mCreditsPhase == CreditsPhase::CREDITS_MAIN1) {
    aFrameCount += 2.0f;
  } else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2) {
    aFrameCount += 400.0f;
  } else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3) {
    aFrameCount += 785.0f;
  } else {
    *theBeforeTiming = nullptr;
    *theAfterTiming = nullptr;
    *theFraction = 0.0f;
    return;
  }

  if (aFrameCount < gCreditsTiming[0].mFrame) {
    *theBeforeTiming = nullptr;
    *theAfterTiming = gCreditsTiming.data();
    *theFraction = aFrameCount / gCreditsTiming[0].mFrame;
  } else {
    for (int i = 0; i < CREDITS_TIMING_COUNT - 1; i++) {
      CreditsTiming *aTiming1 = &gCreditsTiming[i];
      CreditsTiming *aTiming2 = &gCreditsTiming[i + 1];
      TOD_ASSERT(aTiming1->mFrame < aTiming2->mFrame);

      if (aTiming2->mFrame > aFrameCount) {
        *theBeforeTiming = aTiming1;
        *theAfterTiming = aTiming2;
        *theFraction = (aFrameCount - aTiming1->mFrame) / (aTiming2->mFrame - aTiming1->mFrame);
        return;
      }
    }

    *theBeforeTiming = &gCreditsTiming[CREDITS_TIMING_COUNT - 1];
    *theAfterTiming = nullptr;
    *theFraction = 0.0f;
  }
}

Reanimation *CreditScreen::PlayReanim(int theIndex) {
  Reanimation *aCreditsReanim = mApp->ReanimationTryToGet(mCreditsReanimID);
  if (aCreditsReanim) {
    aCreditsReanim->ReanimationDie();
  }

  if (theIndex == 1) {
    aCreditsReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CREDITS_MAIN);
    aCreditsReanim->AssignRenderGroupToPrefix("Background", 1);
    aCreditsReanim->AssignRenderGroupToPrefix("attacher__Zombie", 2);
    aCreditsReanim->AssignRenderGroupToPrefix("Words", 3);
    aCreditsReanim->AssignRenderGroupToPrefix("SpotFront", 3);
  } else if (theIndex == 2) {
    aCreditsReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CREDITS_MAIN2);
    aCreditsReanim->AssignRenderGroupToPrefix("Background", 1);
    aCreditsReanim->AssignRenderGroupToPrefix("attacher__Zombie", 2);
    aCreditsReanim->AssignRenderGroupToPrefix("Words", 3);
    aCreditsReanim->AssignRenderGroupToPrefix("SpotFront", 3);
    aCreditsReanim->AssignRenderGroupToPrefix("attacher__undead", 2);
  } else if (theIndex == 3) {
    aCreditsReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CREDITS_MAIN3);
    aCreditsReanim->AssignRenderGroupToPrefix("Background", 1);
    aCreditsReanim->AssignRenderGroupToPrefix("attacher__Zombie", 2);
    aCreditsReanim->AssignRenderGroupToPrefix("attacher__DiscoLights", 2);
    aCreditsReanim->AssignRenderGroupToPrefix("Words", 3);
    aCreditsReanim->AssignRenderGroupToPrefix("attacher__cattail", 3);
    aCreditsReanim->AssignRenderGroupToPrefix("SpotFront", 3);
    aCreditsReanim->AssignRenderGroupToPrefix("attacher__undead", 2);
  } else {
    TOD_ASSERT(false);
    return nullptr;
  }

  aCreditsReanim->mIsAttachment = true;
  aCreditsReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  mCreditsReanimID = mApp->ReanimationGetID(aCreditsReanim);
  return aCreditsReanim;
}

namespace {
void DrawDisco(Graphics const *g, float theCenterX, float theCenterY, float theTime) {
  float const x1 = std::cos(theTime) * 600.0f;
  float const y1 = std::sin(theTime) * 200.0f;
  float const x2 = std::cos(theTime + std::numbers::pi_v<float> / 2.0f) * 600.0f;
  float const y2 = std::sin(theTime + std::numbers::pi_v<float> / 2.0f) * 200.0f;
  float const x3 = std::cos(theTime + std::numbers::pi_v<float>) * 600.0f;
  float const y3 = std::sin(theTime + std::numbers::pi_v<float>) * 200.0f;
  float const x4 = std::cos(theTime + std::numbers::pi_v<float> + std::numbers::pi_v<float> / 2.0f) * 600.0f;
  float const y4 = std::sin(theTime + std::numbers::pi_v<float> + std::numbers::pi_v<float> / 2.0f) * 200.0f;

  std::array<std::array<TriVertex, 3>, 2> aVerts;
  const uint32_t aColor = Color(255, 255, 255, 128).ToInt();
  aVerts[0][0].x = x1 + theCenterX;
  aVerts[0][0].y = y1 + theCenterY;
  aVerts[0][0].u = 0.0;
  aVerts[0][0].v = 0.0;
  aVerts[0][0].mColor = aColor;
  aVerts[0][1].x = x2 + theCenterX;
  aVerts[0][1].y = y2 + theCenterY;
  aVerts[0][1].u = 1.0;
  aVerts[0][1].v = 0.0;
  aVerts[0][1].mColor = aColor;
  aVerts[0][2].x = x4 + theCenterX;
  aVerts[0][2].y = y4 + theCenterY;
  aVerts[0][2].u = 0.0;
  aVerts[0][2].v = 1.0;
  aVerts[0][2].mColor = aColor;
  aVerts[1][0].x = x4 + theCenterX;
  aVerts[1][0].y = y4 + theCenterY;
  aVerts[1][0].u = 0.0;
  aVerts[1][0].v = 1.0;
  aVerts[1][0].mColor = aColor;
  aVerts[1][1].x = x2 + theCenterX;
  aVerts[1][1].y = y2 + theCenterY;
  aVerts[1][1].u = 1.0;
  aVerts[1][1].v = 0.0;
  aVerts[1][1].mColor = aColor;
  aVerts[1][2].x = x3 + theCenterX;
  aVerts[1][2].y = y3 + theCenterY;
  aVerts[1][2].u = 1.0;
  aVerts[1][2].v = 1.0;
  aVerts[1][2].mColor = aColor;

  g->mDestImage->BltTrianglesTex(IMAGE_REANIM_CREDITS_DISCOLIGHTS, aVerts, Rect(0, 0, g->mDestImage->mWidth, g->mDestImage->mHeight),
                                 Color::WHITE, g->mDrawMode, g->mTransX, g->mTransY);
}
} // namespace

void CreditScreen::DrawFogEffect(Graphics *g, float theTime) const {
  Reanimation const *aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
  int const aFadeAmount = static_cast<int>(theTime * 255.0f);

  constexpr int SIDE_COLUMNS = 4;
  constexpr int LOOK_PERIOD = 40; // of the cel and the color
  for (int x = -SIDE_COLUMNS; x < 14; x++) {
    for (int y = 0; y < 7; y++) {
      const int aCelLook = (x + LOOK_PERIOD) + (x + LOOK_PERIOD + 17) * y;
      int const aCelCol = aCelLook % 8;
      const int aPosX = x * 80 - 15;
      const int aPosY = y * 85 + 200;
      float const aAnimTime = aCreditsReanim->mDefinition->mTracks->mTransformCount * aCreditsReanim->mAnimTime /
                              (aCreditsReanim->mAnimRate * SECONDS_PER_UPDATE);
      float const aTime = aAnimTime * std::numbers::pi_v<float> * 2.0f;
      float const aPhaseX = 6.0f * std::numbers::pi_v<float> * x / 14.0f;
      float const aPhaseY = 6.0f * std::numbers::pi_v<float> * y / 7.0f;
      float const aMotion = 13 + 4 * std::sin(aTime / 900 + aPhaseY) + 8 * std::sin(aTime / 500 + aPhaseX);

      int const aColorVariant = static_cast<int>(255 - (aCelLook % 20) * 1.5f - aMotion * 1.5f);
      int const aLightnessVariant = static_cast<int>(255 - (aCelLook % 20) - aMotion);

      g->SetColorizeImages(true);
      g->SetColor(Color(aColorVariant, aColorVariant, aLightnessVariant, aFadeAmount));
      g->DrawImageCel(IMAGE_FOG, aPosX, aPosY, aCelCol, 0);
      g->SetColorizeImages(false);
    }
  }
}

void CreditScreen::DrawOverlay(Graphics *g) {
  if (mCreditsPhase == CreditsPhase::CREDITS_END) {
    int const aFadeAlpha = TodAnimateCurve(50, 100, mCreditsPhaseCounter, 255, 0, TodCurves::CURVE_LINEAR);
    if (aFadeAlpha > 0) {
      g->SetColor(Color(0, 0, 0, aFadeAlpha));
      g->FillRect(mApp->mScreenBounds);
    }
  }
}

void CreditScreen::DrawFinalCredits(Graphics *g) const {
  g->SetClipRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT - 90);
  std::string const aRawRoleStr = "[CREDITS_ROLES%d]";
  int aCurrentRoleIndex = 1;
  std::string aCurrentRoleStr = TodStringTranslate(StrFormat(aRawRoleStr.c_str(), aCurrentRoleIndex++));
  int aScrollY = BOARD_HEIGHT - static_cast<int>(mFinalScrollProgress * 5.0f);
  while (!aCurrentRoleStr.contains("<Missing")) {
    std::string const aNameStr = TodStringTranslate(std::format("[CREDITS_NAMES{}]", aCurrentRoleIndex - 1));

    if (aCurrentRoleStr[0] == '^') {
      std::string const aHeaderText = aCurrentRoleStr.substr(1); // remove the ^ lol
      aScrollY -= 4;
      aScrollY += TodDrawStringWrappedHelper(g, aHeaderText, Rect(60, aScrollY, 680, 250), FONT_HOUSEOFTERROR16,
                                             Color::WHITE, DrawStringJustification::DS_ALIGN_CENTER, true);
      aScrollY -= 4;
    } else {
      TodDrawStringWrapped(g, aCurrentRoleStr, Rect(60, aScrollY, 300, 250), FONT_HOUSEOFTERROR16, Color::WHITE,
                           DrawStringJustification::DS_ALIGN_RIGHT);
      TodDrawStringWrapped(g, aNameStr, Rect(390, aScrollY, 450, 250), FONT_HOUSEOFTERROR16, Color::WHITE,
                           DrawStringJustification::DS_ALIGN_LEFT);
      int const aRoleHeight =
          TodDrawStringWrappedHelper(g, aCurrentRoleStr, Rect(30, aScrollY, 300, 250), FONT_HOUSEOFTERROR16,
                                     Color::WHITE, DrawStringJustification::DS_ALIGN_RIGHT, false);
      int const aNameHeight =
          TodDrawStringWrappedHelper(g, aNameStr, Rect(390, aScrollY, 450, 250), FONT_HOUSEOFTERROR16,
                                     Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT, false);

      aScrollY += std::max(aRoleHeight, aNameHeight);
    }

    aCurrentRoleStr = TodStringTranslate(StrFormat(aRawRoleStr.c_str(), aCurrentRoleIndex++));
  }

  g->ClearClipRect();
}

void DrawReanimToPreload(Graphics *g, ReanimationType theReanimType) {
  Reanimation aReanim;
  aReanim.mAnimRate = 0.3f;
  aReanim.ReanimationInitializeType(0.0f, 0.0f, theReanimType);
  aReanim.Draw(g);
}

void CreditScreen::Draw(Graphics *g) {
  if (!mPreloaded) {
    g->SetColor(Color::BLACK);
    g->FillRect(mApp->mScreenBounds);
    mDrawCount = 1;
    return;
  }

  mDrawCount++;
  if (mDrawCount == 2) {
    DrawWarmUp(g);
  }
  g->SetColor(Color::BLACK);
  g->FillRect(mApp->mScreenBounds);

  Reanimation *aCreditsReanim = mApp->ReanimationTryToGet(mCreditsReanimID);
  if (!aCreditsReanim || !aCreditsReanim->mDefinition || !aCreditsReanim->mDefinition->mTracks ||
      aCreditsReanim->mDefinition->mTracks->mTransformCount <= 1) {
    return;
  }

  DrawStage(g, *aCreditsReanim);

  if (mDrawBrain) {
    g->DrawImageF(IMAGE_BRAIN, mBrainPosX, mBrainPosY);
  }
}

// Draws everything that the movie will need once, so that it doesn't stutter later
void CreditScreen::DrawWarmUp(Graphics *g) {
  g->DrawImage(IMAGE_BACKGROUND1, 0, 0);
  g->DrawImage(IMAGE_BACKGROUND2, 0, 0);
  g->DrawImage(IMAGE_BACKGROUND3, 0, 0);
  g->DrawImage(IMAGE_BACKGROUND4, 0, 0);
  g->DrawImage(IMAGE_BACKGROUND5, 0, 0);
  DrawReanimToPreload(g, ReanimationType::REANIM_CREDITS_BOSSDANCE);
  DrawReanimToPreload(g, ReanimationType::REANIM_CREDITS_CRAZYDAVE);
  DrawReanimToPreload(g, ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE);
  DrawReanimToPreload(g, ReanimationType::REANIM_CREDITS_STAGE);
  DrawReanimToPreload(g, ReanimationType::REANIM_SUNFLOWER);
}

namespace {
ReanimatorTransform GetTrackTransform(Reanimation &theReanim, const char *theTrackName) {
  ReanimatorTransform aTransform;
  theReanim.GetCurrentTransform(theReanim.FindTrackIndex(theTrackName), &aTransform);
  return aTransform;
}
} // namespace

void CreditScreen::DrawStage(Graphics *g, Reanimation &theCreditsReanim) {
  int const aFrameCount = theCreditsReanim.mDefinition->mTracks->mTransformCount - 1;
  float const aFrameFactor = 1.0f / aFrameCount;
  ReanimatorTransform const aBackground1 = GetTrackTransform(theCreditsReanim, "Background");
  ReanimatorTransform const aBackground2 = GetTrackTransform(theCreditsReanim, "Background2");
  Graphics aBackground2G(*g);

  if (mCreditsPhase == CreditsPhase::CREDITS_END) {
    DrawFinalCredits(g);
  }
  if (aFrameFactor * 125.0f > theCreditsReanim.mAnimTime) {
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2) {
      DrawMain2Backgrounds(g, aBackground2G, theCreditsReanim, aBackground2);
    } else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3) {
      DrawMain3Backgrounds(g, theCreditsReanim, aBackground1);
    }
  }
  theCreditsReanim.DrawRenderGroup(g, 1);

  StageEffects const anEffects = GetStageEffects(theCreditsReanim, aFrameFactor, aBackground1, aBackground2);
  if (aBackground2.mFrame != -1.0f) {
    aBackground2G.mTransX += aBackground2.mTransX - BACKDROP_X;
    if (anEffects.mPool) {
      mApp->mPoolEffect->PoolEffectDraw(&aBackground2G, anEffects.mNightPool);
    }
  }

  DrawActors(g, aBackground2G, theCreditsReanim, anEffects);
  DrawParticles(g);

  if (anEffects.mFog) {
    float const aPercent = TodAnimateCurveFloatTime(aFrameFactor * 189.0f, aFrameFactor * 249.0f,
                                                    theCreditsReanim.mAnimTime, 0.0f, 1.0f, TodCurves::CURVE_LINEAR);
    DrawFogEffect(&aBackground2G, aPercent);
  }
  theCreditsReanim.DrawRenderGroup(g, 3);
}

namespace {
void DrawClippedBackground(Graphics &theGraphics, const ReanimatorTransform &theTransform, Image *theBackground, float theOffsetX = 0.0f, float theOffsetY = 0.0f) {
  if (theTransform.mFrame == -1.0f || theTransform.mImage == nullptr) {
    return;
  }

  theGraphics.ClipRect(static_cast<int>(theTransform.mTransX), static_cast<int>(theTransform.mTransY), theTransform.mImage->mWidth - 1, theTransform.mImage->mHeight - 1);
  theGraphics.DrawImageF(theBackground, theTransform.mTransX - BOARD_WIDTH / 2.0f - (theBackground->mWidth - BACKDROP_WIDTH) / 2.0f + theOffsetX, theTransform.mTransY - BOARD_HEIGHT / 2.0f + theOffsetY);
}
} // namespace

void CreditScreen::DrawMain2Backgrounds(Graphics *g, Graphics &theBackground2G, Reanimation &theCreditsReanim, const ReanimatorTransform &theBackground2) {
  if (theBackground2.mFrame != -1.0f && theBackground2.mImage != nullptr) {
    DrawClippedBackground(theBackground2G, theBackground2, IMAGE_BACKGROUND1);
    theBackground2G.ClearClipRect();
  }

  Graphics aBackground3G(*g);
  DrawClippedBackground(aBackground3G, GetTrackTransform(theCreditsReanim, "Background3"), IMAGE_BACKGROUND1);
  Graphics aBackground4G(*g);
  DrawClippedBackground(aBackground4G, GetTrackTransform(theCreditsReanim, "Background4"), IMAGE_BACKGROUND2);
}

void CreditScreen::DrawMain3Backgrounds(Graphics *g, Reanimation &theCreditsReanim, const ReanimatorTransform &theBackground1) {
  Graphics aBackground1G(*g);
  DrawClippedBackground(aBackground1G, theBackground1, IMAGE_BACKGROUND1, 320.0f, -60.0f);

  ReanimatorTransform const aBackground3 = GetTrackTransform(theCreditsReanim, "Background3");
  if (aBackground3.mFrame != -1.0f) {
    Graphics aBackground3G(*g);
    aBackground3G.mTransX += aBackground3.mTransX - 20.0f;
    aBackground3G.mTransY += aBackground3.mTransY - 260.0f;
    aBackground3G.ClipRect(20, 260, aBackground3.mImage->mWidth - 1,
                           aBackground3.mImage->mHeight - 1);
    aBackground3G.DrawImageF(IMAGE_BACKGROUND3, -220.0f - (IMAGE_BACKGROUND3->mWidth - BACKDROP_WIDTH) / 2.0f, 0.0f);
    aBackground3G.DrawImageF(IMAGE_POOL, 34.0f, 278.0f);
  }

  Graphics aBackground4G(*g);
  DrawClippedBackground(aBackground4G, GetTrackTransform(theCreditsReanim, "Background4"), IMAGE_BACKGROUND2);
}

CreditScreen::StageEffects CreditScreen::GetStageEffects(const Reanimation &theCreditsReanim,
                                                         float theFrameFactor,
                                                         const ReanimatorTransform &theBackground1,
                                                         const ReanimatorTransform &theBackground2) const {
  auto const aIsBetween = [&](float theStartFrame, float theEndFrame) {
    return theCreditsReanim.mAnimTime > theFrameFactor * theStartFrame && theCreditsReanim.mAnimTime < theFrameFactor * theEndFrame;
  };
  bool const aBackground1Visible = theBackground1.mFrame != -1.0f;
  bool const aBackground2Visible = theBackground2.mFrame != -1.0f;

  StageEffects anEffects;
  if (mCreditsPhase == CreditsPhase::CREDITS_MAIN1) {
    if (aIsBetween(203.0f, 268.0f)) {
      anEffects.mPool = true;
    }
    if (aIsBetween(305.0f, 339.0f)) {
      anEffects.mPool = true;
      anEffects.mDoorBottom = aBackground2Visible;
    }
  } else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2) {
    if (aIsBetween(187.0f, 249.0f)) {
      anEffects.mPool = true;
      anEffects.mNightPool = true;
      anEffects.mDiscoLights = aBackground1Visible || aBackground2Visible;
    }
    if (aIsBetween(123.0f, 189.0f) && aBackground1Visible) {
      anEffects.mDiscoLights = true;
    }
    if (aIsBetween(189.0f, 249.0f) && aBackground2Visible) {
      anEffects.mDiscoLights = true;
      anEffects.mFog = true;
    }
  } else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3) {
    anEffects.mChimney = aIsBetween(123.0f, 218.0f) && aBackground2Visible;
    anEffects.mDiscoLights = theCreditsReanim.mAnimTime > theFrameFactor * 217.0f && aBackground1Visible;
    anEffects.mCircle = theCreditsReanim.mAnimTime > theFrameFactor * 240.0f;
  }
  return anEffects;
}

void CreditScreen::DrawActors(Graphics *g, Graphics &theBackground2G, Reanimation &theCreditsReanim, const StageEffects &theEffects) {
  if (theEffects.mDoorBottom) {
    theBackground2G.DrawImage(IMAGE_BACKGROUND3_GAMEOVER_INTERIOR_OVERLAY, -171, 241);
  }
  theCreditsReanim.Draw(g);

  if (theEffects.mDoorBottom) {
    g->ClipRect(48, 0, BOARD_WIDTH + mApp->mSideWidth, BOARD_HEIGHT);
  }
  if (theEffects.mDiscoLights) {
    float const aDiscoTime = theCreditsReanim.mDefinition->mTracks->mTransformCount * theCreditsReanim.mAnimTime /
                             theCreditsReanim.mAnimRate;
    DrawDisco(g, 600.0f, 450.0f, aDiscoTime);
    DrawDisco(g, 200.0f, 450.0f, aDiscoTime);
  }
  if (theEffects.mFog) {
    theBackground2G.DrawImage(IMAGE_REANIM_CREDITS_FOGMACHINE, 600, 200);
  }
  theCreditsReanim.DrawRenderGroup(g, 2);
  if (theEffects.mCircle) {
    DrawAroundCircle(g, theCreditsReanim);
  }

  if (theEffects.mDoorBottom) {
    g->ClearClipRect();
    theBackground2G.DrawImage(IMAGE_BACKGROUND3_GAMEOVER_MASK, -172, 234);
  }
  if (theEffects.mChimney) {
    theBackground2G.DrawImage(IMAGE_BACKGROUND5_GAMEOVER_MASK, -220, 81);
  }
  theCreditsReanim.DrawRenderGroup(g, 3);
}

// The circle that closes at the end is as wide as the board. The rest of the screen is as black as it is.
void CreditScreen::DrawAroundCircle(Graphics *g, Reanimation &theCreditsReanim) const {
  const ReanimatorTransform aCircle = GetTrackTransform(theCreditsReanim, "attacher__Zombie1");
  if (aCircle.mFrame == -1.0f || aCircle.mImage == nullptr) {
    return;
  }

  const Rect &aScreen = mApp->mScreenBounds;
  const int aLeft = std::max(aScreen.mX, static_cast<int>(std::ceil(aCircle.mTransX)) + 1);
  const int aRight = std::min(aScreen.mX + aScreen.mWidth, static_cast<int>(aCircle.mTransX + aCircle.mImage->mWidth * aCircle.mScaleX) - 1);
  g->SetColor(Color::BLACK);
  g->FillRect(aScreen.mX, 0, aLeft - aScreen.mX, BOARD_HEIGHT);
  g->FillRect(aRight, 0, aScreen.mX + aScreen.mWidth - aRight, BOARD_HEIGHT);
}

void CreditScreen::DrawParticles(Graphics *g) const {
  for (TodParticleSystem *aParticle : DataArrayObjects(mApp->mEffectSystem->mParticleHolder->mParticleSystems)) {
    if (!aParticle->mIsAttachment && !aParticle->mDead) {
      aParticle->Draw(g);
    }
  }
}

Reanimation *CreditScreen::FindSubReanim(Reanimation *theReanim, ReanimationType theReanimType) {
  if (theReanim->mDefinition == nullptr) {
    return nullptr; // ANOTHER SIMPLE FIX I MADE
  }
  if (theReanim->mReanimationType == theReanimType) {
    return theReanim;
  }

  for (int i = 0; i < theReanim->mDefinition->mTrackCount; i++) {
    Reanimation *aReanimation = FindReanimAttachment(theReanim->mTrackInstances[i].mAttachmentID);
    if (aReanimation != nullptr) {
      Reanimation *aSubReanim = FindSubReanim(aReanimation, theReanimType);
      if (aSubReanim != nullptr) {
        return aSubReanim;
      }
    }
  }

  return nullptr;
}

void CreditScreen::UpdateBlink() {
  mBlinkCountdown--;
  if (mBlinkCountdown > 0) {
    return;
  }

  mBlinkCountdown = 700;
  Reanimation *aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
  Reanimation *aSunFlowerReanim = FindSubReanim(aCreditsReanim, ReanimationType::REANIM_SUNFLOWER);
  if (aSunFlowerReanim) {
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3) {
      int const aFrameCount = aCreditsReanim->mDefinition->mTracks->mTransformCount - 1;
      float const aFrameFactor = 1.0f / aFrameCount;
      if (aCreditsReanim->mAnimTime > aFrameFactor * 200.0f) {
        return;
      }
    }

    Reanimation *aBlinkReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SUNFLOWER);
    aBlinkReanim->SetFramesForLayer("anim_blink");
    aBlinkReanim->mAnimRate = 15.0f;
    aBlinkReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
    aBlinkReanim->AttachToAnotherReanimation(aSunFlowerReanim, "anim_idle");
  }
}

void CreditScreen::Update() {
  Widget::Update();
  if (!mCreditsPaused && !mMainMenuButton->mIsOver && !mReplayButton->mIsOver) {
    mApp->SetCursor(CURSOR_POINTER);
  }
  if (mDrawCount == 0 || mCreditsPaused) {
    return;
  }

  mUpdateCount++;
  if (mUpdateCount == 1) {
    PreLoadCredits();
    PlayReanim(1);
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN);
    mApp->ClearUpdateBacklog(false);
    mTimerSinceStart.Start();
  } else if (mDontSync || mCreditsPhase == CreditsPhase::CREDITS_END) {
    UpdateMovie();
    if (mCreditsPhase == CreditsPhase::CREDITS_END) {
      mFinalScrollProgress += 0.1f;
      if (mFinalScrollProgress > 260.0f) {
        mFinalScrollProgress = 0.0f;
      }
    }
  } else if (mUpdateCount > 1) {
    Reanimation const *aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
    int const aDurationSinceStart = static_cast<int>(mTimerSinceStart.GetDuration());
    int aDurationReanimation = static_cast<int>((aCreditsReanim->mDefinition->mTracks->mTransformCount * aCreditsReanim->mAnimTime /
                                                 aCreditsReanim->mAnimRate) *
                                                1000.0f);
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2) {
      aDurationReanimation += 57142;
    } else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3) {
      aDurationReanimation += 112000;
    }

    int const aUnsyncedDuration = aDurationSinceStart - aDurationReanimation;
    int aUnsyncedFrames = (aUnsyncedDuration + 5) / 10;
    if (aUnsyncedFrames < 0) {
      TodTrace("[LawnProject] - Movie playing too fast {} frames", 1 - aUnsyncedFrames);
    } else if (aUnsyncedFrames > 2) {
      TodTrace("[LawnProject] - Movie playing too slow {} frames", aUnsyncedFrames - 1);
    }

    if (aUnsyncedDuration > 10000) {
      JumpToFrame(static_cast<CreditsPhase>(static_cast<int>(mCreditsPhase) + 1), 0.0f);
      aUnsyncedFrames = 0;
    }
    while (aUnsyncedFrames > 0) {
      UpdateMovie();
      aUnsyncedFrames--;
    }
  }

  mLastDrawCount = mDrawCount;
  MarkDirty();
}

namespace {
bool ShouldTriggerAnyTimedEvent(Reanimation &theReanim, float theFrameFactor, std::span<const float> theFrames) {
  return std::ranges::any_of(theFrames, [&](float theFrame) {
    return theReanim.ShouldTriggerTimedEvent(theFrameFactor * theFrame);
  });
}
} // namespace

// The sunflower's head for the current word, nullptr when it isn't singing
namespace {
Image *GetSingingHead(const CreditsTiming &theBeforeTiming, const CreditsTiming &theAfterTiming, float theFraction) {
  if (theBeforeTiming.mWordType == CreditWordType::WORD_OFF) {
    return nullptr;
  }

  float const aFramesForWord = theAfterTiming.mFrame - theBeforeTiming.mFrame;
  float const aFramesTillEnd = (1.0f - theFraction) * aFramesForWord;
  if (aFramesForWord * theFraction < 0.2f || aFramesTillEnd < 0.4f) {
    return IMAGE_REANIM_SUNFLOWER_HEAD_SING1;
  }

  switch (theBeforeTiming.mWordType) {
  case CreditWordType::WORD_AA:
    return IMAGE_REANIM_SUNFLOWER_HEAD_SING2;
  case CreditWordType::WORD_EE:
    return IMAGE_REANIM_SUNFLOWER_HEAD_SING3;
  case CreditWordType::WORD_AW:
    return IMAGE_REANIM_SUNFLOWER_HEAD_SING4;
  case CreditWordType::WORD_OH:
    return IMAGE_REANIM_SUNFLOWER_HEAD_SING5;
  default:
    return nullptr;
  }
}
} // namespace

void CreditScreen::UpdateMovie() {
  UpdateBlink();

  Reanimation *aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
  float const aFrameFactor = 1.0f / (aCreditsReanim->mDefinition->mTracks->mTransformCount - 1);

  aCreditsReanim->Update();
  mApp->mEffectSystem->Update();
  mApp->mPoolEffect->PoolEffectUpdate();
  TurnOffTongues(aCreditsReanim, 0);

  aCreditsReanim = AdvancePhase(aCreditsReanim);

  if (mCreditsPhase == CreditsPhase::CREDITS_MAIN1) {
    UpdateMain1Effects(*aCreditsReanim, aFrameFactor);
  } else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2) {
    UpdateUndeadWords(*aCreditsReanim, aFrameFactor);
    UpdateMain2Effects(*aCreditsReanim, aFrameFactor);
  } else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3) {
    UpdateUndeadWords(*aCreditsReanim, aFrameFactor);
    UpdateMain3Effects(*aCreditsReanim, aFrameFactor);
  }

  float aFraction = 0.0f;
  CreditsTiming *aBeforeTiming = nullptr;
  CreditsTiming *aAfterTiming = nullptr;
  GetTiming(&aBeforeTiming, &aAfterTiming, &aFraction);

  Image *aSingingHead = nullptr;
  mDrawBrain = false;
  if (aBeforeTiming && aAfterTiming) {
    UpdateBrain(*aBeforeTiming, *aAfterTiming, aFraction);
    aSingingHead = GetSingingHead(*aBeforeTiming, *aAfterTiming, aFraction);
  }
  UpdateSunflower(*aCreditsReanim, aFrameFactor, aSingingHead);
}

Reanimation *CreditScreen::AdvancePhase(Reanimation *theCreditsReanim) {
  if (mCreditsPhase == CreditsPhase::CREDITS_MAIN1 && theCreditsReanim->mLoopCount > 0) {
    mCreditsPhase = CreditsPhase::CREDITS_MAIN2;
    return PlayReanim(2);
  }
  if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2 && theCreditsReanim->mLoopCount > 0) {
    mCreditsPhase = CreditsPhase::CREDITS_MAIN3;
    return PlayReanim(3);
  }
  if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3 && theCreditsReanim->mLoopCount > 0) {
    mCreditsPhase = CreditsPhase::CREDITS_END;
  } else if (mCreditsPhase == CreditsPhase::CREDITS_END) {
    mCreditsPhaseCounter++;
    if (mCreditsPhaseCounter == 50) {
      mMainMenuButton->SetVisible(true);
      mReplayButton->SetVisible(true);
    }
  }
  return theCreditsReanim;
}

void CreditScreen::AddStrobe() const {
  mApp->AddTodParticle(BOARD_WIDTH / 2.0f, BOARD_HEIGHT / 2.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP),
                       ParticleEffect::PARTICLE_CREDIT_STROBE);
}

void CreditScreen::UpdateMain1Effects(Reanimation &theCreditsReanim, float theFrameFactor) {
  if (ShouldTriggerAnyTimedEvent(theCreditsReanim, theFrameFactor, MAIN1_STROBE_FRAMES)) {
    AddStrobe();
  }
  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 136.5f)) {
    mApp->AddTodParticle(BOARD_WIDTH / 2.0f, BOARD_HEIGHT / 2.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP),
                         ParticleEffect::PARTICLE_CREDITS_RAYSWIPE);
  }
  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 330.0f)) {
    mApp->PlayFoley(FoleyType::FOLEY_SCREAM);
  }
  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 336.0f)) {
    mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_SCREAM);
  }
}

void CreditScreen::UpdateUndeadWords(Reanimation &theCreditsReanim, float theFrameFactor) const {
  ReanimatorTrackInstance *aTrackWords1 = theCreditsReanim.GetTrackInstanceByName("Words");
  ReanimatorTrackInstance *aTrackWords2 = theCreditsReanim.GetTrackInstanceByName("Words2");
  if (theCreditsReanim.mAnimTime < theFrameFactor * 124.0f) {
    aTrackWords1->mTrackColor = Color::BLACK;
    aTrackWords2->mTrackColor = Color::BLACK;
  } else {
    aTrackWords1->mTrackColor = Color::WHITE;
    aTrackWords2->mTrackColor = Color::WHITE;
  }

  Reanimation *aUndeadReanim = FindSubReanim(&theCreditsReanim, ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD);
  if (aUndeadReanim) {
    ReanimatorTrackInstance *aTrackWordsUndead1 = aUndeadReanim->GetTrackInstanceByName("bubbletext1");
    ReanimatorTrackInstance *aTrackWordsUndead2 = aUndeadReanim->GetTrackInstanceByName("bubbletext2");
    ReanimatorTrackInstance *aTrackWordsUndead3 = aUndeadReanim->GetTrackInstanceByName("bubbletext3");
    aTrackWordsUndead1->mTrackColor = Color::BLACK;
    aTrackWordsUndead2->mTrackColor = Color::BLACK;
    aTrackWordsUndead3->mTrackColor = Color::BLACK;

    ReanimatorTrackInstance *aTrackWordsShake = aUndeadReanim->GetTrackInstanceByName("ShakyText");
    if (theCreditsReanim.mAnimTime > theFrameFactor * 112.0f) {
      aTrackWordsShake->mShakeOverride = 2.0f;
    } else {
      aTrackWordsShake->mShakeOverride = 0.0f;
    }
  }

  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 120.0f)) {
    mApp->AddTodParticle(BOARD_WIDTH / 2.0f, BOARD_HEIGHT / 2.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP),
                         ParticleEffect::PARTICLE_CREDITS_ZOMBIEHEADWIPE);
  }
}

void CreditScreen::UpdateMain2Effects(Reanimation &theCreditsReanim, float theFrameFactor) {
  if (ShouldTriggerAnyTimedEvent(theCreditsReanim, theFrameFactor, MAIN2_STROBE_FRAMES)) {
    AddStrobe();
  }
  UpdateMelonSplash(theCreditsReanim, theFrameFactor);
  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 342.0f)) {
    AddStrobe();
  }
  UpdateFogParticle(theCreditsReanim, theFrameFactor);
}

void CreditScreen::UpdateMelonSplash(Reanimation &theCreditsReanim, float theFrameFactor) const {
  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 332.75f)) {
    mApp->AddTodParticle(678.0f, 352.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP),
                         ParticleEffect::PARTICLE_MELONSPLASH);
  }
  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 336.0f)) {
    for (TodParticleSystem *aParticle : DataArrayObjects(mApp->mEffectSystem->mParticleHolder->mParticleSystems)) {
      if (aParticle->mEffectType == ParticleEffect::PARTICLE_MELONSPLASH) {
        aParticle->ParticleSystemDie();
      }
    }
  }
}

void CreditScreen::UpdateFogParticle(Reanimation &theCreditsReanim, float theFrameFactor) {
  float const aFogPosX = GetTrackTransform(theCreditsReanim, "Background2").mTransX + 636.0f - BACKDROP_X;
  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 188.0f)) {
    TodParticleSystem *aFogParticle = mApp->AddTodParticle(aFogPosX, 230.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP),
                                                           ParticleEffect::PARTICLE_CREDITS_FOG);
    mFogParticleID = mApp->ParticleGetID(aFogParticle);
  }
  TodParticleSystem *aFogParticle = mApp->ParticleTryToGet(mFogParticleID);
  if (aFogParticle) {
    if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 248.0f)) {
      aFogParticle->ParticleSystemDie();
      mFogParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
    } else {
      aFogParticle->SystemMove(aFogPosX, 230.0f);
    }
  }
}

void CreditScreen::UpdateMain3Effects(Reanimation &theCreditsReanim, float theFrameFactor) {
  if (theCreditsReanim.ShouldTriggerTimedEvent(theFrameFactor * 65.0f)) {
    mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_APPEARS);
  }
  if (ShouldTriggerAnyTimedEvent(theCreditsReanim, theFrameFactor, MAIN3_STROBE_FRAMES)) {
    AddStrobe();
  }
}

// Moves the brain that hops along the karaoke words
void CreditScreen::UpdateBrain(const CreditsTiming &theBeforeTiming, const CreditsTiming &theAfterTiming, float theFraction) {
  if (theAfterTiming.mBrainType == CreditBrainType::BRAIN_FLY_ON) {
    mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, -50.0f, theAfterTiming.mWordX - 15.0f,
                                          TodCurves::CURVE_EASE_IN_OUT);
    mBrainPosY =
        TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, 505.0f, 485.0f, TodCurves::CURVE_BOUNCE_FAST_MIDDLE);
    mDrawBrain = true;
  } else if (theAfterTiming.mBrainType == CreditBrainType::BRAIN_FAST_ON) {
    mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, theAfterTiming.mWordX - 50.0f,
                                          theAfterTiming.mWordX - 15.0f, TodCurves::CURVE_EASE_IN_OUT);
    mBrainPosY = TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, 485.0f, 505.0f, TodCurves::CURVE_EASE_IN_OUT);
    mDrawBrain = true;
  } else if (theAfterTiming.mBrainType == CreditBrainType::BRAIN_FLY_OFF) {
    mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, theBeforeTiming.mWordX - 15.0f, 850.0f,
                                          TodCurves::CURVE_EASE_IN_OUT);
    mBrainPosY =
        TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, 505.0f, 485.0f, TodCurves::CURVE_BOUNCE_FAST_MIDDLE);
    mDrawBrain = true;
  } else if (theAfterTiming.mBrainType == CreditBrainType::BRAIN_FAST_OFF) {
    mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, theBeforeTiming.mWordX - 15.0f,
                                          theBeforeTiming.mWordX + 25.0f, TodCurves::CURVE_EASE_IN_OUT);
    mBrainPosY = TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, 505.0f, 485.0f, TodCurves::CURVE_EASE_IN_OUT);
    mDrawBrain = true;
  } else if (theBeforeTiming.mBrainType == CreditBrainType::BRAIN_FLY_ON ||
             theBeforeTiming.mBrainType == CreditBrainType::BRAIN_FAST_ON ||
             theBeforeTiming.mBrainType == CreditBrainType::BRAIN_NEXT_WORD) {
    mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, theBeforeTiming.mWordX - 15.0f,
                                          theAfterTiming.mWordX - 15.0f, TodCurves::CURVE_EASE_IN_OUT);
    mBrainPosY =
        TodAnimateCurveFloatTime(0.0f, 1.0f, theFraction, 505.0f, 485.0f, TodCurves::CURVE_BOUNCE_FAST_MIDDLE);
    mDrawBrain = true;
  }
}

void CreditScreen::UpdateSunflower(Reanimation &theCreditsReanim, float theFrameFactor, Image *theSingingHead) const {
  Reanimation *aSunFlowerReanim = FindSubReanim(&theCreditsReanim, ReanimationType::REANIM_SUNFLOWER);
  if (!aSunFlowerReanim) {
    return;
  }

  if (mCreditsPhase != CreditsPhase::CREDITS_MAIN3 || theCreditsReanim.mAnimTime <= theFrameFactor * 255.0f) {
    aSunFlowerReanim->SetImageOverride("anim_idle", theSingingHead);
    return;
  }

  aSunFlowerReanim->SetImageOverride("anim_idle", IMAGE_REANIM_SUNFLOWER_HEAD_WINK);
  Reanimation *aStageReanim = FindSubReanim(&theCreditsReanim, ReanimationType::REANIM_CREDITS_STAGE);
  aSunFlowerReanim->mAnimTime -= aSunFlowerReanim->mAnimRate * SECONDS_PER_UPDATE / aSunFlowerReanim->mFrameCount;
  if (aStageReanim) {
    aStageReanim->mAnimTime -= aStageReanim->mAnimRate * SECONDS_PER_UPDATE / aStageReanim->mFrameCount;
  }
}

void CreditScreen::TurnOffTongues(Reanimation *theReanim, int theParentTrack) {
  if (theReanim->mDefinition == nullptr) {
    return; // A SIMPLE FIX I MADE
  }
  for (int aTrackIndex = 0; aTrackIndex < theReanim->mDefinition->mTrackCount; aTrackIndex++) {
    ReanimatorTrackInstance *aTrackInstance = &theReanim->mTrackInstances[aTrackIndex];
    if (theReanim->mReanimationType == ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE && theParentTrack % 4 != 1 &&
        CompareNoCase(theReanim->mDefinition->mTracks[aTrackIndex].mName, "anim_tongue") == 0) {
      aTrackInstance->mRenderGroup = RENDER_GROUP_HIDDEN;
    }

    Reanimation *aAttachedReanim = FindReanimAttachment(aTrackInstance->mAttachmentID);
    if (aAttachedReanim) {
      TurnOffTongues(aAttachedReanim, aTrackIndex);
    }
  }
}

void CreditScreen::JumpToFrame(CreditsPhase thePhase, float theFrame) {
  mMainMenuButton->SetVisible(false);
  mReplayButton->SetVisible(false);
  mCreditsPhaseCounter = 0;
  mApp->mEffectSystem->EffectSystemFreeAll();

  Reanimation *aReanim = nullptr;
  if (thePhase == CreditsPhase::CREDITS_END) {
    aReanim = PlayReanim(3);
  } else {
    aReanim = PlayReanim(static_cast<int>(thePhase) + 1);
  }

  float const aFrameFactor = 1.0f / (aReanim->mDefinition->mTracks->mTransformCount - 1);
  double aMusicOffset = theFrame * 12142.0f;
  int aJumpMilliseconds = static_cast<int>(theFrame * 1000.0f / 7.0f);
  if (thePhase == CreditsPhase::CREDITS_MAIN1) {
    if (theFrame >= 368.0f) {
      aMusicOffset = 12142.0f * (theFrame - 368.0f) + 4634474.0f;
    } else if (theFrame >= 340.0f) {
      aMusicOffset = 12142.0f * (theFrame - 340.0f) + 4280738.0f;
    } else if (theFrame >= 304.0f) {
      aMusicOffset = 12142.0f * (theFrame - 304.0f) + 3825710.0f;
    } else if (theFrame >= 272.0f) {
      aMusicOffset = 12142.0f * (theFrame - 272.0f) + 3421764.0f;
    } else if (theFrame >= 144.0f) {
      aMusicOffset = 12142.0f * (theFrame - 144.0f) + 1805688.0f;
    } else if (theFrame >= 128.0) {
      aMusicOffset = 12142.0f * (theFrame - 128.0f) + 1603662.0f;
    }
  } else if (thePhase == CreditsPhase::CREDITS_MAIN2) {
    if (theFrame >= 320.0f) {
      aMusicOffset = 12142.0f * (theFrame - 320.0f) + 9069118.0f;
      aJumpMilliseconds += 57142;
    } else if (theFrame >= 248.0f) {
      aMusicOffset = 12142.0f * (theFrame - 248.0f) + 8159850.0f;
      aJumpMilliseconds += 57142;
    } else if (theFrame >= 188.0f) {
      aMusicOffset = 12142.0f * (theFrame - 188.0f) + 7401454.0f;
      aJumpMilliseconds += 57142;
    } else if (theFrame >= 124.0f) {
      aMusicOffset = 12142.0f * (theFrame - 124.0f) + 6593548.0f;
      aJumpMilliseconds += 57142;
    } else {
      aMusicOffset = 12142.0f * theFrame + 5026370.0f;
      aJumpMilliseconds += 57142;
    }
  } else if (thePhase == CreditsPhase::CREDITS_MAIN3) {
    if (theFrame >= 240.0f) {
      aMusicOffset = 12142.0f * (theFrame - 240.0f) + 12897822.0f;
      aJumpMilliseconds += 112000;
    } else if (theFrame >= 216.0f) {
      aMusicOffset = 12142.0f * (theFrame - 216.0f) + 12594510.0f;
      aJumpMilliseconds += 112000;
    } else if (theFrame >= 124.0f) {
      aMusicOffset = 12142.0f * (theFrame - 124.0f) + 11434414.0f;
      aJumpMilliseconds += 112000;
    } else {
      aMusicOffset = 12142.0f * theFrame + 9864866.0;
      aJumpMilliseconds += 112000;
    }
  } else if (thePhase == CreditsPhase::CREDITS_END) {
    aMusicOffset = 14047138;
    aJumpMilliseconds += 159142;
  }

  mApp->mMusic->PlayFromOffset(MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN, static_cast<int>(aMusicOffset) - 900, 1.0f);
  if (thePhase == CreditsPhase::CREDITS_END) {
    aReanim->mAnimTime = 1.0;
  } else {
    aReanim->mAnimTime = aFrameFactor * theFrame;
  }

  mCreditsPhase = thePhase;
  mTimerSinceStart.SetStartTime(aJumpMilliseconds);
}

void CreditScreen::KeyChar(SexyChar theChar) {
  if (mCreditsPaused || !mApp->mDebugKeysEnabled) {
    return;
  }

  if (theChar == '1') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 0.0f);
  } else if (theChar == '2') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 128.0f);
  } else if (theChar == '3') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 144.0f);
  } else if (theChar == '4') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 272.0f);
  } else if (theChar == '5') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 304.0f);
  } else if (theChar == '6') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 340.0f);
  } else if (theChar == '7') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 368.0f);
  } else if (theChar == 'q') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 0.0f);
  } else if (theChar == 'w') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 124.0f);
  } else if (theChar == 'e') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 188.0f);
  } else if (theChar == 'r') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 248.0f);
  } else if (theChar == 't') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 320.0f);
  } else if (theChar == 'a') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 0.0f);
  } else if (theChar == 's') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 124.0f);
  } else if (theChar == 'd') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 216.0f);
  } else if (theChar == 'f') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 240.0f);
  } else if (theChar == 'g') {
    CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 324.0f);
  } else if (theChar == 'n') {
    mDontSync = !mDontSync;
  }
}

void CreditScreen::PauseCredits() {
  if (mCreditsPaused) {
    return;
  }

  mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_SCREAM);
  mApp->PlaySample(SOUND_PAUSE);
  mCreditsPaused = true;
  int const aDurationOnPause = static_cast<int>(mTimerSinceStart.GetDuration());
  mApp->mMusic->GameMusicPause(true);

  if (mApp->LawnMessageBox("[CREDITS_PAUSE_HEADER]", "[CREDITS_PAUSE_BODY]",
                           "[CREDITS_RESUME_BUTTON]", "[MAIN_MENU_BUTTON]", Dialog::BUTTONS_YES_NO) == Dialog::ID_NO) {
    mApp->KillCreditScreen();
    mApp->DoBackToMain();
  }

  mCreditsPaused = false;
  mApp->mMusic->GameMusicPause(false);
  mTimerSinceStart.SetStartTime(aDurationOnPause);
}

void CreditScreen::KeyDown(KeyCode theKey) {
  if (mCreditsPaused) {
    return;
  }

  if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_ESCAPE) {
    PauseCredits();
  }
}

void CreditScreen::ButtonPress(int theId) {
  if (theId == CreditScreen::CREDITS_BUTTON_MAIN_MENU) {
    mApp->PlaySample(SOUND_GRAVEBUTTON);
  } else if (theId == CreditScreen::CREDITS_BUTTON_REPLAY) {
    mApp->PlaySample(SOUND_TAP);
  }
}

void CreditScreen::ButtonDepress(int theId) {
  if (theId == CreditScreen::CREDITS_BUTTON_MAIN_MENU) {
    mApp->KillCreditScreen();
    mApp->DoBackToMain();
  } else if (theId == CreditScreen::CREDITS_BUTTON_REPLAY) {
    mApp->KillCreditScreen();
    mApp->ShowCreditScreen();
  }
}

void CreditScreen::MouseUp(int x, int y, int theClickCount) {
}
