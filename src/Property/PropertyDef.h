#pragma once
#include "common.h"
#include "Property/PropertyData.h"
#include <cstddef> // for offsetof()

constexpr bool LogProperty = false;

struct PropertyDef
{
	static constexpr int Flag_ConfigIgnore    = 0x0001; // if we're loading from config, don't attempt to read this
	static constexpr int Flag_ConfigMandatory = 0x0002; // if we're loading from config, error if this property was undefined
	static constexpr int Flag_ConfigParseText = 0x0004; // if we're loading from config, run string through ParseText()
	static constexpr int Flag_Script          = 0x0008; // if populating data from Script output, try to fill this value
	static constexpr int Flag_ScriptMandatory = 0x0010; // if populating data from Script output, error if there was no column data for this
	static constexpr int Flag_DontRefreshCopy = 0x0020;

	PropertyDef(const char* name, PropertyType type, int offset, size_t size, int flags = 0)
		: mName(name)
		, mType(type)
		, mOffset(offset)
		, mSize(size)
		, mFlags(flags)
	{
		if (LogProperty) printf("ctor\n");
	}

	PropertyDef(const PropertyDef& other)
	{
		if (LogProperty) printf("copy ctor\n");
		memcpy(this, &other, sizeof(other));
	}

	~PropertyDef()
	{
		if (LogProperty) printf("dtor\n");
	}

	const char* mName;
	PropertyType mType;
	int mOffset;
	size_t mSize;
	int mFlags;
};

// reflection data for a Reflectable
struct PropReflectData
{
	typedef std::vector<PropertyDef> TDefArray;
	TDefArray mDefs;

	void Add(const PropertyDef& def)
	{
		// possibly temporary sanity check: more of an issue for PropertyData_Copy() than anything else
		switch(def.mType)
		{
		case PropertyType::Int:         assert(def.mSize == sizeof(IntPropertyData));         break;
		case PropertyType::Float:       assert(def.mSize == sizeof(FloatPropertyData));       break;
		case PropertyType::Bool:        assert(def.mSize == sizeof(BoolPropertyData));        break;
		case PropertyType::FixedString: assert(def.mSize == sizeof(FixedStringPropertyData)); break;
		default:                        assert(false);                                        break;
		}

		mDefs.push_back(def);
	}

	PropertyDef* Find(const char* name)
	{
		for(PropertyDef& def : mDefs)
			if (!strcmp(def.mName, name))
				return &def;
		assert(false);
		return nullptr;
	}

	void Log() const
	{
		for(const PropertyDef& def : mDefs)
			printf("%s %d\n", def.mName, def.mOffset);
	}
};

// class which can be reflected
// container for properties, this does implement virtual methods (so has a vtable overhead), there are fewer of these than there are properties.
// while this could be accomplished without the requirement that reflectable things derive this, it's not that restrictive and is convenient to use.
typedef unsigned int THash;
struct Reflectable
{
	// derived classes implement these (rename GetType() to GetReflectableType()?)
	virtual THash GetType() const = 0; // reflectable types are extensible. return a unique FourCCs (will trigger -Wmultichar)
	virtual void Reflect(PropReflectData& reflect) const = 0; // call reflect.Add() for members you want reflected

	// Reflect() implementations can call
	// - _Add(data, "label", &mName, labelFlags);
	// rather than
	// - refect.Add(PropertyDef("label", PropertyType::FixedString, offsetof(Device, mName),  sizeof(mName ), labelFlags ));
	// untested with multiple inheritance where we aren't the first parent, and subsequent 'this' offsetting
	template<typename T>
	void _Add(PropReflectData& reflectData, const char* name, const T* propertyData, int flags = 0) const
	{
		static_assert(std::is_base_of<PropertyData, T>()); // only support PropertyData derived types (but not PropertyData itself)
		reflectData.Add(PropertyDef(name, T::Type, (char*)propertyData - (char*)this, sizeof(*propertyData), flags)); // #ptrmaths
	}

	// reflection data accessor
	// caches data using a static map with 'type' as the key
	const PropReflectData& GetReflectionData() const;

	// property definition lookup
	// required for bindings
	// propBase should be a member inside 'this'
	const PropertyDef* GetPropDefFor(const PropertyData* propBase) const;
};

inline std::string FourCC(THash type)
{
	char text[5];
	text[0] = (type >> 24);
	text[1] = (type >> 16) & 0xff;
	text[2] = (type >> 8)  & 0xff;
	text[3] = (type >> 0)  & 0xff;
	text[4] = 0;
	return std::string(text);
}
