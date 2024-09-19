#include "Property/PropertyReflect.h"

typedef std::map<THash, Reflectable::Data*> TReflectionMap;
TReflectionMap gReflectionMap;

void Reflectable::Static_Done()
{
	for(const std::pair<THash, Reflectable::Data*>& pair : gReflectionMap)
		delete pair.second;

	gReflectionMap.clear();
}

const Reflectable::Data& Reflectable::GetReflectionData() const
{
	THash type = GetType();
	TReflectionMap::const_iterator iter = gReflectionMap.find(type);

	if (iter == gReflectionMap.end())
	{
		Reflectable::Data* data = new Reflectable::Data;

		Reflect(*data);
		gReflectionMap.emplace(type, data);
	}

	return *gReflectionMap[type];
}

const PropertyDef* Reflectable::GetPropDefFor(const PropertyData* propBase) const
{
	const Reflectable::Data& data = GetReflectionData();
	std::string debugType = FourCC(GetType()); // concession towards terrible assert()
	int propOffset = GetPropOffset(propBase);

	for(const PropertyDef& def : data.mDefs)
		if (def.mOffset == propOffset)
			return &def;

	assert(false);
	return nullptr;
}
