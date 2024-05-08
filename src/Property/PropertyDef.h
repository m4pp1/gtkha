#pragma once
#include "common.h"

// Source will define DevicePropertyDef[], to reduce duplication
class DevicePropertyDef
{
public:
	enum class EType { Bool, Int, Float, String, Enum, Num };

	DevicePropertyDef() : mType(EType::Num) {}
	DevicePropertyDef(const char* name, const EType type)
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
typedef std::vector<DevicePropertyDef> TDevicePropertyDefArray;
