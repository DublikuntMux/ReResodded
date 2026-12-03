#pragma once

#include <cstdint>

namespace Sexy {
// Name of an OpenGL texture.
using TextureHandle = uint32_t;
inline constexpr TextureHandle NO_TEXTURE = 0;
} // namespace Sexy
