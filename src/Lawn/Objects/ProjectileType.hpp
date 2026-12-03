#pragma once

#include "Common/ObjectType.hpp"

class Projectile;
struct ProjectileDefinition;

namespace Projectiles {
class Pea;
class SnowPea;
class Cabbage;
class Melon;
class Puff;
class WinterMelon;
class Fireball;
class Star;
class Spike;
class Basketball;
class Kernel;
class Cob;
class Butter;
class ZombiePea;
} // namespace Projectiles

template <>
struct ObjectClasses<Projectile> {
  using Definition = ProjectileDefinition;
  using List = ClassList<Projectiles::Pea, Projectiles::SnowPea, Projectiles::Cabbage, Projectiles::Melon, Projectiles::Puff,
                         Projectiles::WinterMelon, Projectiles::Fireball, Projectiles::Star, Projectiles::Spike, Projectiles::Basketball,
                         Projectiles::Kernel, Projectiles::Cob, Projectiles::Butter, Projectiles::ZombiePea>;
};

using ProjectileType = ObjectType<Projectile>;
