#pragma once

#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <cstddef>
#include <memory>
#include <ranges>
#include <span>
#include <string_view>
#include <type_traits>

// Classes that derive from a common base, in the order in which the game goes through them. They don't have to be complete.
template <typename... Classes>
struct ClassList {
  static constexpr int SIZE = sizeof...(Classes);

  template <typename T>
  static consteval int GetIndex() {
    static_assert((std::is_same_v<T, Classes> || ...), "The class has to be added to its list");
    int anIndex = 0;
    (void)((std::is_same_v<T, Classes> || (++anIndex, false)) || ...);
    return anIndex;
  }
};

// The kinds of projectiles, zombies, plants and coins are classes. To add one, write a class that derives from ClassOf and has a static
// member DEFINITION with what is the same for all its objects, overrides what it does differently, and is in the list of its
// base class. An ObjectType then stands for the class where there is no object: in lists, seed packets or saved games.

// Specialized for every base class: List is the ClassList of the classes that derive from it, and Definition is what every
// one of them has in a static member DEFINITION.
template <typename Base>
struct ObjectClasses;

namespace Detail {
template <typename T>
consteval std::string_view GetSignature() {
#ifdef _MSC_VER
  return __FUNCSIG__;
#else
  return __PRETTY_FUNCTION__;
#endif
}

// The name of a class as it is in the code, without its namespace.
template <typename T>
consteval std::string_view GetClassName() {
  constexpr std::string_view PROBE = GetSignature<int>();
  constexpr size_t PREFIX = PROBE.find("int");
  constexpr size_t SUFFIX = PROBE.size() - PREFIX - 3;
  std::string_view aName = GetSignature<T>();
  aName = aName.substr(PREFIX, aName.size() - PREFIX - SUFFIX);
  const size_t aNamespace = aName.substr(0, aName.find('<')).rfind("::");
  return aNamespace != std::string_view::npos ? aName.substr(aNamespace + 2) : aName;
}
} // namespace Detail

// One of the classes that derive from Base, or none of them. It is known by its place in the list of classes, so that it can
// be used where the classes are not complete and at compile time.
template <typename Base>
class ObjectType {
public:
  using Definition = ObjectClasses<Base>::Definition;

  struct ClassInfo {
    std::string_view mName;
    const Definition *mDefinition;
    std::unique_ptr<Base> (*mCreate)();
  };

  // None of the classes
  constexpr ObjectType() = default;

  template <typename T>
  static constexpr ObjectType Of() noexcept {
    return ObjectType(ObjectClasses<Base>::List::template GetIndex<T>());
  }

  static constexpr int GetCount() noexcept {
    return ObjectClasses<Base>::List::SIZE;
  }

  static constexpr ObjectType FromIndex(int theIndex) noexcept {
    return theIndex >= 0 && theIndex < GetCount() ? ObjectType(theIndex) : ObjectType();
  }

  static ObjectType FromName(std::string_view theName) {
    const std::span<const ClassInfo> anInfos = GetClassInfos();
    const auto anInfo = std::ranges::find(anInfos, theName, &ClassInfo::mName);
    return anInfo != anInfos.end() ? ObjectType(static_cast<int>(anInfo - anInfos.begin())) : ObjectType();
  }

  // The classes from one to before another, in their order
  static constexpr auto Range(ObjectType theFirst, ObjectType theEnd) {
    return std::views::iota(theFirst.mIndex, theEnd.mIndex) | std::views::transform([](int theIndex) { return ObjectType(theIndex); });
  }

  // All classes, in their order
  static constexpr auto All() {
    return Range(ObjectType(0), ObjectType(GetCount()));
  }

  constexpr int GetIndex() const {
    return mIndex;
  }

  constexpr explicit operator bool() const {
    return mIndex >= 0;
  }

  friend constexpr auto operator<=>(ObjectType, ObjectType) = default;

  // The name of the class
  std::string_view GetName() const {
    return *this ? GetClassInfos()[mIndex].mName : std::string_view();
  }

  const Definition &operator*() const {
    return *GetClassInfos()[mIndex].mDefinition;
  }

  const Definition *operator->() const {
    return GetClassInfos()[mIndex].mDefinition;
  }

  // Returns null if there is no class to create an object of.
  std::unique_ptr<Base> Create() const {
    return *this ? GetClassInfos()[mIndex].mCreate() : nullptr;
  }

  // Specialized where all classes are complete, with MakeClassInfos
  static std::span<const ClassInfo> GetClassInfos();

  template <typename... Classes>
  static constexpr std::array<ClassInfo, sizeof...(Classes)> MakeClassInfos(ClassList<Classes...> /*unused*/) {
    return {
        ClassInfo{Detail::GetClassName<Classes>(), &Classes::DEFINITION, &MakeObject<Classes>}...};
  }

private:
  int mIndex = -1;

  constexpr explicit ObjectType(int theIndex) noexcept : mIndex(theIndex) {
  }

  template <typename T>
  static std::unique_ptr<Base> MakeObject() {
    if constexpr (std::derived_from<T, Base>) {
      return std::make_unique<T>();
    } else {
      return nullptr;
    }
  }
};

// Values for all classes that derive from Base.
template <typename Base, typename T>
class TypeArray : public std::array<T, ObjectClasses<Base>::List::SIZE> {
public:
  constexpr T &operator[](ObjectType<Base> theType) {
    return std::array<T, ObjectClasses<Base>::List::SIZE>::operator[](theType.GetIndex());
  }

  constexpr const T &operator[](ObjectType<Base> theType) const {
    return std::array<T, ObjectClasses<Base>::List::SIZE>::operator[](theType.GetIndex());
  }
};

// Stands for a class when objects are asked what they are. Not constant, as linkers may merge equal constants.
using ClassId = const char *;

namespace Detail {
template <typename T>
inline char gClassTag;
}

template <typename T>
constexpr ClassId GetClassId() {
  return &Detail::gClassTag<T>;
}

// Implements what the base of a class asks about the class: class Pea : public ClassOf<Pea, Projectile>.
// Root is the base class that has the list, and Parent is Root, a class that derives directly from it, or another ClassOf.
template <typename T, typename Root, typename Parent = Root>
class ClassOf : public Parent {
  friend T;
  ClassOf() = default;
  ClassOf(const ClassOf &) = default;
  ClassOf(ClassOf &&) = default;

public:
  ClassOf &operator=(const ClassOf &) = default;
  ClassOf &operator=(ClassOf &&) = default;
  ~ClassOf() override = default;

  // The factory instantiates these overrides when it constructs the registered class.
  // NOLINTNEXTLINE(portability-template-virtual-member-function)
  ObjectType<Root> GetType() const override {
    return ObjectType<Root>::template Of<T>();
  }

protected:
  // NOLINTNEXTLINE(portability-template-virtual-member-function)
  bool IsOfClass(ClassId theClass) const override {
    return theClass == GetClassId<T>() || theClass == GetClassId<Parent>() || Parent::IsOfClass(theClass);
  }
};
