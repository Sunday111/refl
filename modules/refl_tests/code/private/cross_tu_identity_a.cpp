#include "cross_tu_identity.hpp"

const refl::Type* GetCrossTranslationUnitTypeFromA()
{
    return refl::GetTypeInfo<CrossTranslationUnitType>();
}

refl::TypeRegistry* GetCrossTranslationUnitRegistryFromA()
{
    return refl::GetTypeRegistry();
}

std::size_t GetCrossTranslationUnitRegistryCountFromA()
{
    return refl::GetTypeRegistry()->GetTypesCount();
}

edt::GUID StaticGuidFromA()
{
    return refl::GetStaticTypeGUID<StaticIdentity>();
}
std::string_view StaticNameFromA()
{
    return refl::GetStaticTypeInfo<StaticIdentity>().type_name;
}
