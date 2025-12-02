#include "Property/Reflectable.h"

typedef std::map<THash, Reflectable::TypeInfo*> TReflectionMap;
TReflectionMap gReflectionMap;

void Reflectable::Static_Done()
{
	for(const std::pair<THash, Reflectable::TypeInfo*>& pair : gReflectionMap)
		delete pair.second;

	gReflectionMap.clear();
}

const Reflectable::TypeInfo& Reflectable::GetReflectionData() const
{
	THash type = GetType();
	TReflectionMap::const_iterator iter = gReflectionMap.find(type);

	if (iter == gReflectionMap.end())
	{
		Reflectable::TypeInfo* data = new Reflectable::TypeInfo;

		Reflect(*data);
		gReflectionMap.emplace(type, data);
	}

	return *gReflectionMap[type];
}

const PropertyDef* Reflectable::GetPropDefFor(const PropertyData* propBase) const
{
	const Reflectable::TypeInfo& data = GetReflectionData();
	std::string debugType = FourCC(GetType()); // concession towards terrible assert()
	int propOffset = GetPropOffset(propBase);

	for(const PropertyDef& def : data.mDefs)
		if (def.mOffset == propOffset)
			return &def;

	assert(false);
	return nullptr;
}
