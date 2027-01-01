#include <cstdint>
#include <type_traits>

#include "cross_tu_identity.hpp"
#include "gtest/gtest.h"
#include "refl/get_static_type_info.hpp"

namespace
{
struct OwnerBase
{
    int field = 0;
    void Method() {}
};

struct OwnerDerived : OwnerBase
{
    int own_field = 0;
    void OwnMethod() {}
};
struct ForeignOwner
{
    int field = 0;
    void Method() {}
};

template <auto field>
concept CanAddOwnerField =
    requires { refl::StaticClassTypeInfo<OwnerDerived>("OwnerDerived", {}).template Field<"field", field>(); };

template <auto method>
concept CanAddOwnerMethod =
    requires { refl::StaticClassTypeInfo<OwnerDerived>("OwnerDerived", {}).template Method<"method", method>(); };

template <auto field>
concept CanAddRuntimeOwnerField =
    requires(refl::TypeReflector<OwnerDerived>& rt) { rt.template AddField<field>("field"); };

template <auto method>
concept CanAddRuntimeOwnerMethod =
    requires(refl::TypeReflector<OwnerDerived>& rt) { rt.template AddMethod<method>("method"); };

template <typename Info>
concept CanFindDuplicateMethod = requires(const Info& info) { info.template GetMethod<"same">(); };

template <typename Info>
concept CanFindMissingField = requires(const Info& info) { info.template GetField<"missing">(); };

template <typename Info>
concept CanFindMissingMethod = requires(const Info& info) { info.template GetMethod<"missing">(); };

int ReflectedMethod()
{
    return 1;
}
int DuplicateMethodOne()
{
    return 1;
}
int DuplicateMethodTwo()
{
    return 2;
}

struct StaticInfoHost
{
    [[nodiscard]] static constexpr auto ReflectType()
    {
        return refl::StaticClassTypeInfo<StaticInfoHost>("StaticInfoHost", {})
            .Method<"ReflectedMethod", &ReflectedMethod>();
    }
};

enum class OptionalEnum : std::uint8_t
{
    One,
    Two
};
}  // namespace

namespace refl
{
template <>
struct TypeReflectionProvider<OptionalEnum>
{
    [[nodiscard]] static constexpr auto ReflectType()
    {
        return StaticEnumTypeInfo<OptionalEnum>(
                   "OptionalEnum",
                   edt::GUID::Create("D59108CD-A7C2-419C-A0F3-8D72846B08C2"))
            .Value(OptionalEnum::One, "One")
            .Value(OptionalEnum::Two, "Two");
    }
};
}  // namespace refl

TEST(StaticTypeInfoTest, SupportsConceptsLookupAndOptionalEnumParsing)
{
    static_assert(refl::IsTypeStaticallyReflected<OptionalEnum>);
    static_assert(refl::IsTypeStaticallyReflected<const OptionalEnum>);
    static_assert(refl::HasConstexprReflectionProvider<OptionalEnum>);
    static_assert(refl::HasConstexprRelectionProvider<OptionalEnum>);
    static_assert(std::is_same_v<
                  decltype(refl::GetStaticTypeInfo<const OptionalEnum>()),
                  decltype(refl::GetStaticTypeInfo<OptionalEnum>())>);

    constexpr auto parsed = refl::TryParseEnum<OptionalEnum>("Two");
    static_assert(parsed.has_value() && *parsed == OptionalEnum::Two);
    static_assert(!refl::TryParseEnum<OptionalEnum>("Missing").has_value());

    constexpr auto info = StaticInfoHost::ReflectType();
    static_assert(info.HasMethod("ReflectedMethod"));
    static_assert(info.GetMethod<"ReflectedMethod">() == &ReflectedMethod);
    static_assert(!CanFindMissingField<decltype(info)>);
    static_assert(!CanFindMissingMethod<decltype(info)>);

    static_assert(CanAddOwnerField<&OwnerDerived::own_field>);
    static_assert(!CanAddOwnerField<&OwnerBase::field>);
    static_assert(!CanAddOwnerField<&OwnerDerived::field>);
    static_assert(!CanAddOwnerField<&ForeignOwner::field>);
    static_assert(CanAddOwnerMethod<&OwnerDerived::OwnMethod>);
    static_assert(!CanAddOwnerMethod<&OwnerBase::Method>);
    static_assert(!CanAddOwnerMethod<&OwnerDerived::Method>);
    static_assert(!CanAddOwnerMethod<&ForeignOwner::Method>);
    static_assert(CanAddRuntimeOwnerField<&OwnerDerived::own_field>);
    static_assert(!CanAddRuntimeOwnerField<&OwnerBase::field>);
    static_assert(!CanAddRuntimeOwnerField<&OwnerDerived::field>);
    static_assert(!CanAddRuntimeOwnerField<&ForeignOwner::field>);
    static_assert(CanAddRuntimeOwnerMethod<&OwnerDerived::OwnMethod>);
    static_assert(!CanAddRuntimeOwnerMethod<&OwnerBase::Method>);
    static_assert(!CanAddRuntimeOwnerMethod<&OwnerDerived::Method>);
    static_assert(!CanAddRuntimeOwnerMethod<&ForeignOwner::Method>);

    constexpr auto duplicate_methods = refl::StaticClassTypeInfo<StaticInfoHost>("DuplicateMethods", {})
                                           .Method<"same", &DuplicateMethodOne>()
                                           .Method<"same", &DuplicateMethodTwo>();
    static_assert(duplicate_methods.HasMethod("same"));
    static_assert(duplicate_methods.AllMethods.Size() == 1);
    static_assert(duplicate_methods.AllMethods.IsAmbiguous("same"));
    static_assert(!CanFindDuplicateMethod<decltype(duplicate_methods)>);
}

namespace
{
struct InheritedIdentity : StaticIdentity
{
};

struct Left : StaticIdentity
{
    int field{};
    static constexpr auto ReflectType() { return refl::StaticClassTypeInfo<Left>("Left", {}).Base<StaticIdentity>(); }
};
struct Right : StaticIdentity
{
    static constexpr auto ReflectType() { return refl::StaticClassTypeInfo<Right>("Right", {}).Base<StaticIdentity>(); }
};
struct Diamond : Left, Right
{
    static constexpr auto ReflectType()
    {
        return refl::StaticClassTypeInfo<Diamond>("Diamond", {}).Base<Left>().Base<Right>();
    }
};
struct First : virtual StaticIdentity
{
    static constexpr auto ReflectType() { return refl::StaticClassTypeInfo<First>("First", {}).Base<StaticIdentity>(); }
};
struct Second : virtual StaticIdentity
{
    virtual ~Second() = default;
    virtual void Run() = 0;
    static constexpr auto ReflectType()
    {
        return refl::StaticClassTypeInfo<Second>("Second", {}).Base<StaticIdentity>();
    }
};
struct Shared : First, Second
{
    static constexpr auto ReflectType()
    {
        return refl::StaticClassTypeInfo<Shared>("Shared", {}).Base<First>().Base<Second>();
    }
};
struct Offset : Shared
{
    void Run() override {}
    static constexpr auto ReflectType() { return refl::StaticClassTypeInfo<Offset>("Offset", {}).Base<Shared>(); }
};

TEST(StaticReflection, SharesIdentityByValue)
{
    EXPECT_EQ(StaticGuidFromA(), refl::GetStaticTypeGUID<StaticIdentity>());
    EXPECT_EQ(StaticNameFromA(), refl::GetStaticTypeInfo<StaticIdentity>().type_name);
}

TEST(StaticReflection, SkipsAmbiguousBase)
{
    Diamond object;
    int count = 0;
    refl::ForEachBaseView(
        object,
        [&]<class T>(T& view)
        {
            static_assert(std::is_same_v<T, Left> || std::is_same_v<T, Right>);
            EXPECT_EQ(&view, static_cast<T*>(&object));
            ++count;
        });
    EXPECT_EQ(count, 2);
}

TEST(StaticReflection, VisitsSharedVirtualBaseOnce)
{
    const Offset instance;
    const Shared& object = instance;
    int count = 0;
    refl::ForEachBaseView(
        object,
        [&]<class T>(T& view)
        {
            static_assert(std::is_const_v<T>);
            EXPECT_EQ(&view, static_cast<T*>(&object));
            ++count;
        });
    EXPECT_EQ(count, 3);
}

TEST(StaticReflection, AdjustsTransitiveBase)
{
    Offset object;
    Second* result = nullptr;
    refl::ForEachBaseView(
        object,
        [&]<class T>(T& view)
        {
            if constexpr (std::is_same_v<T, Second>) result = &view;
        });
    EXPECT_EQ(result, static_cast<Second*>(&object));
}
}  // namespace

template <class Base>
concept AcceptsBase = requires { refl::StaticClassTypeInfo<Left>("Left", {}).template Base<Base>(); };
static_assert(!AcceptsBase<const StaticIdentity>);

template <>
struct refl::TypeReflectionProvider<InheritedIdentity>
{
    static void ReflectType(refl::TypeReflector<InheritedIdentity>& type)
    {
        type.SetName("InheritedIdentity");
        type.SetGUID(edt::GUID::Create("1E2ABA8B-0984-441C-B613-C7451FE8B415"));
    }
};

namespace
{
template <class T>
concept HasBaseViews = requires(T& value) { refl::ForEachBaseView(value, [](auto&) {}); };
static_assert(!HasBaseViews<InheritedIdentity>);
static_assert(!refl::IsTypeStaticallyReflected<InheritedIdentity>);
struct DynamicLeaf : InheritedIdentity
{
    static void ReflectType(refl::TypeReflector<DynamicLeaf>& type)
    {
        type.SetName("DynamicLeaf");
        type.SetGUID(edt::GUID::Create("9CFE3E77-555D-4C1B-BEFC-10253629D2C2"));
        type.SetBaseClass<InheritedIdentity>();
    }
};
TEST(StaticReflection, RespectsDynamicProviderForDerivedClass)
{
    EXPECT_TRUE(refl::GetTypeInfo<DynamicLeaf>()->IsA(refl::GetTypeInfo<InheritedIdentity>()->GetGuid()));
}
}  // namespace
