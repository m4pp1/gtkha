#include "Property/Reflectable.h"

typedef std::map<THash, Reflectable::TypeInfo*> TReflectionMap;
TReflectionMap gReflectionMap;

void Reflectable::Static_Done()
{
	for(const std::pair<THash, Reflectable::TypeInfo*>& pair : gReflectionMap)
		delete pair.second;

	gReflectionMap.clear();
}

const Reflectable::TypeInfo& Reflectable::GetTypeInfo() const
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
	const Reflectable::TypeInfo& data = GetTypeInfo();
	std::string debugType = FourCC(GetType());
	int propOffset = GetPropOffset(propBase);

	for(const PropertyDef& def : data.mDefs)
		if (def.mOffset == propOffset)
			return &def;

	// check further up the callstack to determine what we're trying to bind as we don't have a name here
	assertm(false, "attempt to bind a property of %s which has not been reflected in its (or an ancestors) Reflect() function\n", debugType.c_str());
	return nullptr;
}
