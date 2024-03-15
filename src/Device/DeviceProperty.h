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

// Device instances will contain DevicePropertyData[], the specific Data for the Def
// (hopefully ultimately we can avoid having to keep the Def pointer in the Data)
class DevicePropertyData
{
public:
	DevicePropertyData(const DevicePropertyDef* def)
		: mDef(def)
	{
		if (GetType() == DevicePropertyDef::EType::String)
			strcpy(AllocString(), "");
	}

	DevicePropertyData(const DevicePropertyData& Other)
		: mDef(Other.mDef)
	{
		if (GetType() == DevicePropertyDef::EType::String)
			strcpy(AllocString(), Other.mData.mString);
		else
			mData = Other.mData;
	}

	~DevicePropertyData()
	{
		if (GetType() == DevicePropertyDef::EType::String)
			delete[] mData.mString;
	}

	void CopyDataFrom(const DevicePropertyData& other)
	{
		assert(GetType() == other.GetType());
		if (GetType() == DevicePropertyDef::EType::String)
			strcpy(mData.mString, other.mData.mString);
		else
			mData = other.mData;
	}

	void SetBool(bool enabled) { assert(GetType()==DevicePropertyDef::EType::Bool); mData.mEnabled = enabled; }
	bool GetBool() const { assert(GetType()==DevicePropertyDef::EType::Bool); return mData.mEnabled; }

	void SetInt(int value) { assert(GetType()==DevicePropertyDef::EType::Int); mData.mIntValue = value; }
	float GetInt() const { assert(GetType()==DevicePropertyDef::EType::Int); return mData.mIntValue; }

	void SetFloat(float value) { assert(GetType()==DevicePropertyDef::EType::Float); mData.mFloatValue = value; }
	float GetFloat() const { assert(GetType()==DevicePropertyDef::EType::Float); return mData.mFloatValue; }

	template<typename T> void SetEnum(T value) { assert(GetType()==DevicePropertyDef::EType::Enum); mData.mIntValue = (int)value; }
	template<typename T> T GetEnum() const { assert(GetType()==DevicePropertyDef::EType::Enum); return static_cast<T>(mData.mIntValue); }

	void SetString(const char* string)
	{
		assert(GetType()==DevicePropertyDef::EType::String);

		size_t len = strlen(string);
		if (len < FixedStringLength)
			strcpy(mData.mString, string);
		else
		{
			assert(false); // TODO: error
			len = std::min(len, FixedStringLength - 1);
			strncpy(mData.mString, string, len);
			mData.mString[len] = 0;
		}
	}
	const char* GetString() const { assert(GetType()==DevicePropertyDef::EType::String); return mData.mString; }

private:
	char* AllocString()
	{
		mData.mString = new char[FixedStringLength];
		return mData.mString;
	}

	const DevicePropertyDef* mDef;
	DevicePropertyDef::EType GetType() const { return mDef->GetType(); }

	static const size_t FixedStringLength = 512;

	union
	{
		bool  mEnabled;
		int   mIntValue;
		float mFloatValue;
		char* mString = nullptr;
	} mData;
};

typedef std::vector<DevicePropertyData> TDevicePropertyDataArray;
