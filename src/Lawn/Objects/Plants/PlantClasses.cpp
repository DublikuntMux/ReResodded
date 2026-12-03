#include <span>

#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp" // IWYU pragma: keep (class definitions for MakeClassInfos)

template <>
std::span<const SeedType::ClassInfo> SeedType::GetClassInfos() {
  static constexpr auto CLASSES = MakeClassInfos(ObjectClasses<Plant>::List());
  return CLASSES;
}
