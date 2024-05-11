#pragma once
#include "common.h"
#include "Property/PropertyDef.h"
#include "Property/PropertyBinding.h"

// Device instances will contain PropertyData[], the specific Data for the Def
// (hopefully ultimately we can avoid having to keep the Def pointer in the Data)
class PropertyData
{
public:
	// Helper constructors; for now we'll pass a default here. Ultimately it might be better to store a default PropertyData in the PropertyDef
	// Note: obviously we use overloading to have get varying type data in, and it'll assert if you gave a value which doesn't match the def's type
	PropertyData(const PropertyDef* def, const int   value)            : PropertyData(def) { SetInt   (value); }
	PropertyData(const PropertyDef* def, const float value)            : PropertyData(def) { SetFloat (value); }
	PropertyData(const PropertyDef* def, const bool  value)            : PropertyData(def) { SetBool  (value); }
	PropertyData(const PropertyDef* def, const char* value)            : PropertyData(def) { SetString(value); }
	template<typename T> PropertyData(const PropertyDef* def, T value) : PropertyData(def) { SetEnum<T>(value); }

	PropertyData(const PropertyDef* def)
		: mDef(def)
	{
		if (GetType() == PropertyDef::EType::String)
			strcpy(AllocString(), "");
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

	void SetBool(bool enabled) { assert(GetType()==PropertyDef::EType::Bool); mData.mEnabled = enabled; Updated(); }
	bool GetBool() const       { assert(GetType()==PropertyDef::EType::Bool); return mData.mEnabled; }

	void  SetInt(int value) { assert(GetType()==PropertyDef::EType::Int); mData.mIntValue = value; Updated(); }
	float GetInt() const    { assert(GetType()==PropertyDef::EType::Int); return mData.mIntValue; }

	void  SetFloat(float value) { assert(GetType()==PropertyDef::EType::Float); mData.mFloatValue = value; Updated(); }
	float GetFloat() const      { assert(GetType()==PropertyDef::EType::Float); return mData.mFloatValue; }

	template<typename T> void SetEnum(T value) { assert(GetType()==PropertyDef::EType::Enum); mData.mIntValue = (int)value; Updated(); }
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

		Updated();
	}
	const char* GetString() const { assert(GetType()==PropertyDef::EType::String); return mData.mString; }

	const PropertyDef* GetDef() const { return mDef; }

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

	union
	{
		bool  mEnabled;
		int   mIntValue;
		float mFloatValue;
		char* mString = nullptr;
	} mData;
};

typedef std::vector<PropertyData> TDevicePropertyDataArray;
