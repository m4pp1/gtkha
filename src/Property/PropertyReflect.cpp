#include "Property/PropertyReflect.h"

typedef std::map<THash, Reflectable::Data*> TReflectionMap;
TReflectionMap gReflectionMap;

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

	int propOffset = (char*)propBase - (char*)this; // #ptrmaths

	for(const PropertyDef& def : data.mDefs)
		if (def.mOffset == propOffset)
			return &def;

	assert(false);
	return nullptr;
}
