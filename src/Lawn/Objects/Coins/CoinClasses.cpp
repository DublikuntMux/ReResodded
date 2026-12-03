#include <span>

#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Coins/AllCoins.hpp" // IWYU pragma: keep (class definitions for MakeClassInfos)

template <>
std::span<const CoinType::ClassInfo> CoinType::GetClassInfos() {
  static constexpr auto CLASSES = MakeClassInfos(ObjectClasses<Coin>::List());
  return CLASSES;
}
