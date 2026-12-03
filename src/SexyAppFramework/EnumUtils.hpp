#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <ranges>
#include <type_traits>
#include <utility>

namespace Sexy {

// std::array sized by an enumerator count that can also be indexed directly with that enum.
// Example: EnumArray<PlantDefinition, SeedType::NUM_SEED_TYPES> gPlantDefs; gPlantDefs[SeedType::SEED_PEASHOOTER]
template <typename T, auto Count>
  requires std::is_enum_v<decltype(Count)>
struct EnumArray : std::array<T, static_cast<std::size_t>(Count)> {
  using EnumType = decltype(Count);
  using BaseType = std::array<T, static_cast<std::size_t>(Count)>;
  using BaseType::operator[];

  constexpr T &operator[](EnumType theIndex) {
    return BaseType::operator[](static_cast<std::size_t>(theIndex));
  }

  constexpr const T &operator[](EnumType theIndex) const {
    return BaseType::operator[](static_cast<std::size_t>(theIndex));
  }
};

// Opt-in bitwise operators for scoped flag enums:
//   template <> inline constexpr bool ENABLE_BITMASK_OPERATORS<MyFlags> = true;
template <typename E>
inline constexpr bool ENABLE_BITMASK_OPERATORS = false;

template <typename E>
concept BitmaskEnum = std::is_enum_v<E> && ENABLE_BITMASK_OPERATORS<E>;

template <BitmaskEnum E>
constexpr E operator|(E theLeft, E theRight) noexcept {
  using Bits = std::common_type_t<unsigned int, std::make_unsigned_t<std::underlying_type_t<E>>>;
  return static_cast<E>(static_cast<Bits>(std::to_underlying(theLeft)) | static_cast<Bits>(std::to_underlying(theRight)));
}

template <BitmaskEnum E>
constexpr E operator&(E theLeft, E theRight) noexcept {
  using Bits = std::common_type_t<unsigned int, std::make_unsigned_t<std::underlying_type_t<E>>>;
  return static_cast<E>(static_cast<Bits>(std::to_underlying(theLeft)) & static_cast<Bits>(std::to_underlying(theRight)));
}

template <BitmaskEnum E>
constexpr E operator~(E theValue) noexcept {
  using Bits = std::common_type_t<unsigned int, std::make_unsigned_t<std::underlying_type_t<E>>>;
  return static_cast<E>(~static_cast<Bits>(std::to_underlying(theValue)));
}

template <BitmaskEnum E>
constexpr E &operator|=(E &theLeft, E theRight) {
  return theLeft = theLeft | theRight;
}

template <BitmaskEnum E>
constexpr E &operator&=(E &theLeft, E theRight) {
  return theLeft = theLeft & theRight;
}

template <BitmaskEnum E>
constexpr bool HasFlag(E theValue, E theFlag) noexcept {
  using Bits = std::common_type_t<unsigned int, std::make_unsigned_t<std::underlying_type_t<E>>>;
  return (static_cast<Bits>(std::to_underlying(theValue)) & static_cast<Bits>(std::to_underlying(theFlag))) != 0;
}

// Half-open range [theFirst, theEnd) of consecutive enumerators, usable in range-based for loops.
template <typename E>
  requires std::is_enum_v<E>
constexpr auto EnumRange(E theFirst, E theEnd) {
  using Index = std::common_type_t<int, std::underlying_type_t<E>>;
  const auto aFirst = static_cast<Index>(theFirst);
  const auto anEnd = static_cast<Index>(theEnd);
  return std::views::iota(aFirst, std::max(aFirst, anEnd)) |
         std::views::transform([](Index theIndex) { return static_cast<E>(theIndex); });
}

} // namespace Sexy
