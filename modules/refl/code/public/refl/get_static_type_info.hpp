#pragma once

#include "edt/template/is_specialization.hpp"
#include "reflection_provider.hpp"
#include "reflector/type_reflector.hpp"
#include "static_type/traits.hpp"
#include "type_registry.hpp"

namespace refl
{

template <typename T>
[[nodiscard]] inline constexpr auto GetStaticTypeInfo()
{
    static_assert(IsTypeStaticallyReflected<T>);
    using Canonical = std::remove_cv_t<T>;
    if constexpr (HasConstexprReflectTypeMethod<T>)
    {
        return Canonical::ReflectType();
    }
    else
    {
        return TypeReflectionProvider<Canonical>::ReflectType();
    }
}

template <typename T>
[[nodiscard]] inline constexpr edt::GUID GetStaticTypeGUID()
{
    return GetStaticTypeInfo<T>().guid;
}

namespace detail
{
template <typename... Seen, typename T, typename Visitor, typename Base, typename... Rest>
constexpr void VisitBases(T& object, Visitor& visitor, std::tuple<Base, Rest...>*)
{
    if constexpr ((std::is_same_v<Base, Seen> || ...))
    {
        if constexpr (sizeof...(Rest) > 0)
            detail::VisitBases<Seen...>(object, visitor, static_cast<std::tuple<Rest...>*>(nullptr));
    }
    else
    {
        using View = std::conditional_t<std::is_const_v<T>, const Base, Base>;
        if constexpr (std::is_convertible_v<T*, View*>)
        {
            View& view = object;
            visitor(view);
        }
        [&]<typename... Ancestors>(std::tuple<Ancestors...>*)
        {
            if constexpr (sizeof...(Rest) + sizeof...(Ancestors) > 0)
                detail::VisitBases<Seen..., Base>(
                    object,
                    visitor,
                    static_cast<std::tuple<Ancestors..., Rest...>*>(nullptr));
        }(static_cast<typename decltype(GetStaticTypeInfo<Base>())::BaseClasses*>(nullptr));
    }
}
}  // namespace detail

template <typename T, typename Visitor>
    requires IsTypeStaticallyReflected<T> && detail::IsStaticClassTypeInfo<decltype(GetStaticTypeInfo<T>())> &&
             (!std::is_volatile_v<T>)
constexpr void ForEachBaseView(T& object, Visitor&& visitor)
{
    using Bases = typename decltype(GetStaticTypeInfo<T>())::BaseClasses;
    if constexpr (std::tuple_size_v<Bases> > 0) detail::VisitBases(object, visitor, static_cast<Bases*>(nullptr));
}
}  // namespace refl

#include "static_type/class_to_dynamic.hpp"

namespace refl
{

// Some utilities

template <typename Test>
concept IsStaticallyReflectedEnum = requires() {
    { GetStaticTypeInfo<Test>() } -> detail::IsStaticEnumTypeInfo;
};

template <IsStaticallyReflectedEnum T>
[[nodiscard]] inline constexpr std::string_view EnumToString(T value)
{
    return GetStaticTypeInfo<T>().ToString(value);
}

template <IsStaticallyReflectedEnum T>
[[nodiscard]] inline constexpr bool TryParseEnum(std::string_view str, T& out_value)
{
    return GetStaticTypeInfo<T>().TryParse(str, out_value);
}

template <IsStaticallyReflectedEnum T>
[[nodiscard]] inline constexpr std::optional<T> TryParseEnum(std::string_view str)
{
    return GetStaticTypeInfo<T>().TryParse(str);
}

template <IsStaticallyReflectedEnum T>
[[nodiscard]] inline constexpr T ParseEnum(std::string_view str)
{
    return GetStaticTypeInfo<T>().Parse(str);
}

}  // namespace refl
