#pragma once
#include "common.h"
#include "Property/PropertyData.h"

constexpr bool LogProperty = false;

// per-class definition of a single property
struct PropertyDef
{
	static constexpr int Flag_ConfigIgnore    = 0x0001; // if we're loading from config, don't attempt to read this
	static constexpr int Flag_ConfigMandatory = 0x0002; // if we're loading from config, error if this property was undefined
	static constexpr int Flag_ConfigParseText = 0x0004; // if we're loading from config, run string through ParseText()
	static constexpr int Flag_Script          = 0x0008; // if populating data from Script output, try to fill this value
	static constexpr int Flag_ScriptMandatory = 0x0010; // if populating data from Script output, error if there was no column data for this
	static constexpr int Flag_DontRefreshCopy = 0x0020;

	PropertyDef(const char* name, PropertyType type, int offset, int flags = 0)
		: mName(name)
		, mType(type)
		, mOffset(offset)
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
	int mFlags;
};
