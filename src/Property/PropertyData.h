#pragma once
#include "common.h"
#include "Property/PropertyDef.h"
#include "Property/PropertyStorage.h"
#include "Property/PropertyBinding.h"

// Device instances will contain PropertyData[], the specific Data for the Def
// (hopefully ultimately we can avoid having to keep the Def pointer in the Data)
class PropertyData
{
public:
	PropertyData(const PropertyDef* def)
		: mDef(def)
	{
		const PropertyStorage& defValue = def->GetDefault();

		mData = defValue;

		if (GetType() == PropertyDef::EType::String)
			strcpy(AllocString(), defValue.mString);
	}

	PropertyData(const PropertyData& Other)
		: mDef(Other.mDef)
	{
		if (GetType() == PropertyDef::EType::String)
			strcpy(AllocString(), Other.mData.mString);
		else
			mData = Other.mData;
	}

	~PropertyData()
	{
		if (GetType() == PropertyDef::EType::String)
			delete[] mData.mString;

		Deleted();
	}

	void CopyDataFrom(const PropertyData& other, bool triggerUpdate = true)
	{
		assert(GetType() == other.GetType());
		if (GetType() == PropertyDef::EType::String)
			strcpy(mData.mString, other.mData.mString);
		else
			mData = other.mData;

		if (triggerUpdate)
			Updated();
	}

	void SetBool(bool enabled) { assert(GetType()==PropertyDef::EType::Bool); mData.mEnabled = enabled; mAssigned = true; Updated(); }
	bool GetBool() const       { assert(GetType()==PropertyDef::EType::Bool); return mData.mEnabled; }

	void  SetInt(int value) { assert(GetType()==PropertyDef::EType::Int); mData.mIntValue = value; mAssigned = true; Updated(); }
	float GetInt() const    { assert(GetType()==PropertyDef::EType::Int); return mData.mIntValue; }

	void  SetFloat(float value) { assert(GetType()==PropertyDef::EType::Float); mData.mFloatValue = value; mAssigned = true; Updated(); }
	float GetFloat() const      { assert(GetType()==PropertyDef::EType::Float); return mData.mFloatValue; }

	template<typename T> void SetEnum(T value) { assert(GetType()==PropertyDef::EType::Enum); mData.mIntValue = (int)value; mAssigned = true; Updated(); }
	template<typename T> T    GetEnum() const  { assert(GetType()==PropertyDef::EType::Enum); return static_cast<T>(mData.mIntValue); }

	void SetString(const std::string& string) { SetString(string.c_str()); }
	void SetString(const char* string)
	{
		assert(GetType()==PropertyDef::EType::String);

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

		mAssigned = true;
		Updated();
	}
	const char* GetString() const { assert(GetType()==PropertyDef::EType::String); return mData.mString; }

	const PropertyDef* GetDef() const { return mDef; }
	const bool HasBeenAssigned() const { return mAssigned; }

private:
	char* AllocString()
	{
		mData.mString = new char[FixedStringLength];
		return mData.mString;
	}

	const PropertyDef* mDef;
	PropertyDef::EType GetType() const { return mDef->GetType(); }

	void Updated()
	{
	    PropertyBinding::Updated(this);
	}

	void Deleted()
	{
	    PropertyBinding::Remove(this);
	}

	static const size_t FixedStringLength = 512;

	PropertyStorage mData;
	bool mAssigned = false;
};

typedef std::vector<PropertyData> TDevicePropertyDataArray;
