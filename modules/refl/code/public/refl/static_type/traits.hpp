#pragma once

#include "../reflection_provider.hpp"
#include "class.hpp"
#include "enum.hpp"
#include "fundamental.hpp"

namespace refl
{
template <typename Test>
concept IsStaticTypeInfoTrait = detail::IsStaticClassTypeInfo<Test> || detail::IsStaticEnumTypeInfo<Test> ||
                                detail::IsStaticFundamentalTypeInfo<Test>;

template <typename Info, typename T>
concept StaticTypeInfoFor =
    IsStaticTypeInfoTrait<Info> && std::same_as<typename Info::ReflectedType, std::remove_cv_t<T>>;

template <typename T>
concept HasConstexprReflectTypeMethod = requires() {
    { std::remove_cv_t<T>::ReflectType() } -> StaticTypeInfoFor<T>;
};

template <typename T>
concept HasConstexprReflectionProvider = requires() {
    { TypeReflectionProvider<std::remove_cv_t<T>>::ReflectType() } -> StaticTypeInfoFor<T>;
};

template <typename T>
concept HasConstexprRelectionProvider = HasConstexprReflectionProvider<T>;

template <typename T>
concept IsTypeStaticallyReflected = HasConstexprReflectTypeMethod<T> || HasConstexprReflectionProvider<T>;
}  // namespace refl
