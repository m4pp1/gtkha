#include "PropertyData.h"

typedef void (*TCopyFunc)(const struct PropertyData& from, struct PropertyData& to);
typedef std::map<PropertyType, TCopyFunc> TCopyMap;
TCopyMap gTypeCopy;

static void RegisterTypeCopy(const PropertyType type, TCopyFunc copyFunc)
{
	gTypeCopy.emplace(type, copyFunc);
}

// ideally would be automatically triggered during startup eg. via static, didn't work when i tried it
void PropertyData_RegisterCopyFuncs()
{
	RegisterTypeCopy(PropertyType::Int,         IntPropertyData::Copy);
	RegisterTypeCopy(PropertyType::Float,       FloatPropertyData::Copy);
	RegisterTypeCopy(PropertyType::Bool,        BoolPropertyData::Copy);
	RegisterTypeCopy(PropertyType::FixedString, FixedStringPropertyData::Copy);
}

// possibly it would make more sense to have the whole def, this will suffice
void PropertyData_Copy(PropertyType type, const PropertyData* from, PropertyData* to, bool triggerUpdate)
{
	assert(from); // refs are preferable?
	assert(to);

	assert(gTypeCopy.find(type) != gTypeCopy.end());
	TCopyFunc func = gTypeCopy[type];
	(*func)(*from, *to);

	// trigger callback
	if (triggerUpdate)
		to->Updated();
}

size_t PropertyData_GetSize(PropertyType type)
{
	switch(type)
	{
	case PropertyType::Int:         return sizeof(IntPropertyData);
	case PropertyType::Float:       return sizeof(FloatPropertyData);
	case PropertyType::Bool:        return sizeof(BoolPropertyData);
	case PropertyType::FixedString: return sizeof(FixedStringPropertyData);
	}

	assert(false);
	return 0;
}
