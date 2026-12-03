#include <span>

#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp" // IWYU pragma: keep (class definitions for MakeClassInfos)

template <>
std::span<const ZombieType::ClassInfo> ZombieType::GetClassInfos() {
  static constexpr auto CLASSES = MakeClassInfos(ObjectClasses<Zombie>::List());
  return CLASSES;
}
