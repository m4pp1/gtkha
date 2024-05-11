#pragma once
#include "common.h"

class PropertyDef
{
public:
	enum class EType { Bool, Int, Float, String, Enum, Num };

	static constexpr int Flag_Ignore    = 0x0001; // if we're loading from config, don't attempt to read this
	static constexpr int Flag_Mandatory = 0x0002; // if we're loading from config, error if this property was undefined
	static constexpr int Flag_ParseText = 0x0004; // if we're loading from config, run string through ParseText()

	PropertyDef() : mType(EType::Num) {}
	PropertyDef(const char* name, const EType type, const int flags = 0)
		: mName(name)
		, mType(type)
		, mFlags(flags)
	{
	}

	const char* GetName() const { return mName; }
	EType GetType() const { return mType; }

	void SetFlags(int flags) { mFlags = flags; }
	int GetFlags() const { return mFlags; }
	void SetFlagMask(int flags) { mFlags |=  flags; }
	void ClrFlagMask(int flags) { mFlags &= ~flags; }

private:
	const char* mName;
	EType mType;
	int mFlags;
};

typedef std::vector<PropertyDef> TDevicePropertyDefArray;
