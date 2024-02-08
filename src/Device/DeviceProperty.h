#pragma once
#include "common.h"

// Source will define DevicePropertyDef[], to reduce duplication
class DevicePropertyDef
{
public:
	enum class EType { Bool, Float, Num };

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

// Device instances will contain DevicePropertyData[], the specific Data for the Def
// (hopefully ultimately we can avoid having to keep the Def pointer in the Data)
class DevicePropertyData
{
public:
	DevicePropertyData(const DevicePropertyDef* def)
		: mDef(def)
	{
	}

	void CopyDataFrom(const DevicePropertyData& other)
	{
		assert(GetType() == other.GetType());
		mData = other.mData;
	}

	void SetBool(bool enabled) { assert(GetType()==DevicePropertyDef::EType::Bool); mData.mEnabled = enabled; }
	bool GetBool() const { assert(GetType()==DevicePropertyDef::EType::Bool); return mData.mEnabled; }

	void SetFloat(float value) { assert(GetType()==DevicePropertyDef::EType::Float); mData.mValue = value; }
	float GetFloat() const { assert(GetType()==DevicePropertyDef::EType::Float); return mData.mValue; }

private:
	const DevicePropertyDef* mDef;
	DevicePropertyDef::EType GetType() const { return mDef->GetType(); }

	union
	{
		bool mEnabled;
		float mValue;
	} mData;
};

typedef std::vector<DevicePropertyData> TDevicePropertyDataArray;
