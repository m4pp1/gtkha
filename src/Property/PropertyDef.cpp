#include "PropertyDef.h"

typedef std::map<THash, PropReflectData*> TReflectionMap;
TReflectionMap gReflectionMap;

const PropReflectData& Reflectable::GetReflectionData() const
{
    THash type = GetType();
    TReflectionMap::const_iterator iter = gReflectionMap.find(type);

    if (iter == gReflectionMap.end())
    {
        PropReflectData* data = new PropReflectData;

        Reflect(*data);
        gReflectionMap.emplace(type, data);
    }

    return *gReflectionMap[type];
}

const PropertyDef* Reflectable::GetPropDefFor(const PropertyData* propBase) const
{
    const PropReflectData& data = GetReflectionData();
    std::string debugType = FourCC(GetType()); // concession towards terrible assert()

    int propOffset = (char*)propBase - (char*)this;

    for(const PropertyDef& def : data.mDefs)
        if (def.mOffset == propOffset)
            return &def;

    assert(false);
    return nullptr;
}
