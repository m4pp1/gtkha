#pragma once
#include "common.h"

// Device has a number of DeviceProperty
// possibly we could separate the {name,type} from {value}
// since these are the same for every Device from a Source
class DeviceProperty
{
public:
	enum class EType { Bool, Float, Num };

	DeviceProperty() : mType(EType::Num) {}
	DeviceProperty(const char* name, const EType type)
		: mName(name)
		, mType(type)
	{
	}

	EType GetType() const { return mType; }

	void CopyDataFrom(const DeviceProperty& other)
	{
		assert(mType == other.mType);
		mData = other.mData;
	}

	void SetBool(bool enabled) { assert(mType==EType::Bool); mData.mEnabled = enabled; }
	bool GetBool() const { assert(mType==EType::Bool); return mData.mEnabled; }

	void SetFloat(float value) { assert(mType==EType::Float); mData.mValue = value; }
	float GetFloat() const { assert(mType==EType::Float); return mData.mValue; }

private:
	const char* mName;
	EType mType;
	union
	{
		bool mEnabled;
		float mValue;
	} mData;
};

typedef std::vector<DeviceProperty> TDeviceProperties;
