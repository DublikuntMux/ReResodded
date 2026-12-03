#include <span>

#include "Objects/Projectile.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/Projectiles/LobbedProjectiles.hpp" // IWYU pragma: keep (class definitions for MakeClassInfos)
#include "Objects/Projectiles/Peas.hpp"              // IWYU pragma: keep
#include "Objects/Projectiles/Shots.hpp"             // IWYU pragma: keep

template <>
std::span<const ProjectileType::ClassInfo> ProjectileType::GetClassInfos() {
  static constexpr auto CLASSES = MakeClassInfos(ObjectClasses<Projectile>::List());
  return CLASSES;
}
