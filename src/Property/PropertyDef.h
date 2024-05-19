#pragma once
#include "common.h"
#include "Property/PropertyStorage.h"

class PropertyDef
{
public:
	enum class EType { Bool, Int, Float, String, Enum, Num };

	static constexpr int Flag_Ignore    = 0x0001; // if we're loading from config, don't attempt to read this
	static constexpr int Flag_Mandatory = 0x0002; // if we're loading from config, error if this property was undefined
	static constexpr int Flag_ParseText = 0x0004; // if we're loading from config, run string through ParseText()

	PropertyDef() : mType(EType::Num) {}

	// helper constructors (it might be less ambiguous to just derive PropertyDef types, as long as they don't add data, i think that's ok)
	PropertyDef(const char* name, const int   value, const int flags = 0) : PropertyDef(name, EType::Int,    flags) { mDefault.mIntValue   = value; }
	PropertyDef(const char* name, const float value, const int flags = 0) : PropertyDef(name, EType::Float,  flags) { mDefault.mFloatValue = value; }
	PropertyDef(const char* name, const bool  value, const int flags = 0) : PropertyDef(name, EType::Bool,   flags) { mDefault.mEnabled    = value; }
	PropertyDef(const char* name, const char* value, const int flags = 0) : PropertyDef(name, EType::String, flags) { mDefault.mString     = (char*)value; }
	template<typename T> PropertyDef(const char* name, T value, const int flags = 0) : PropertyDef(name, EType::Enum, flags) { mDefault.mIntValue = (int)value; }

	const char* GetName() const { return mName; }
	EType GetType() const { return mType; }

	void SetFlags(int flags) { mFlags = flags; }
	int GetFlags() const { return mFlags; }
	void SetFlagMask(int flags) { mFlags |=  flags; }
	void ClrFlagMask(int flags) { mFlags &= ~flags; }

	const PropertyStorage& GetDefault() const { return mDefault; }

protected:
	// hide the main constructor, helpers will call this
	PropertyDef(const char* name, const EType type, const int flags = 0)
		: mName(name)
		, mType(type)
		, mFlags(flags)
	{
	}

private:
	const char* mName;
	EType mType;
	PropertyStorage mDefault;
	int mFlags;
};

typedef std::vector<PropertyDef> TDevicePropertyDefArray;
