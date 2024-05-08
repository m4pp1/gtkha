#pragma once
#include "common.h"

// Source will define DevicePropertyDef[], to reduce duplication
class PropertyDef
{
public:
	enum class EType { Bool, Int, Float, String, Enum, Num };

	PropertyDef() : mType(EType::Num) {}
	PropertyDef(const char* name, const EType type)
		: mName(name)
		, mType(type)
	{
	}

	const char* GetName() const { return mName; }
	EType GetType() const { return mType; }

private:
	const char* mName;
	EType mType;
};
typedef std::vector<PropertyDef> TDevicePropertyDefArray;
