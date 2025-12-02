#pragma once
#include "common.h"
#include "Property/PropertyBinding.h"

// PropertyType is not extensible, all types must be declared here
enum class PropertyType
{
	Invalid = -1,
	Int,
	Float,
	Bool,
	FixedString,
};

// baseclass for per-instance data for a single property
// all derived types must be implemented here (see PropertyType above) and
// - store *only* the specific data
// - expose Set()ters, really only so they can trigger binding updates
// note
// - we want to avoid having virtual methods as it bloats each property with a vtable pointer
struct PropertyData // fka PropertyData
{
	~PropertyData()
	{
		PropertyBinding::Deleted(this);
	}

	void Updated()
	{
		PropertyBinding::Updated(this);
	}
};

struct IntPropertyData : PropertyData
{
	IntPropertyData() = default;
	IntPropertyData(int value) { Set(value, false); } // pass false, nothing can have established a binding at this point
	void Set(int value, bool update = true) { mValue = value; if (update) Updated(); }
	int Get() const { return mValue; }
	static constexpr PropertyType Type = PropertyType::Int;

	// can probably do this with macros. key thing is make sure you call 'Set' with false to avoid endless recursion
	static void Copy(const PropertyData& from, PropertyData& to)
	{
		const IntPropertyData& afrom = (const IntPropertyData&)from;
		IntPropertyData& ato = (IntPropertyData&)to;

		ato.Set(afrom.mValue, false);
	}

	int mValue;
};

struct FloatPropertyData : PropertyData
{
	FloatPropertyData() = default;
	FloatPropertyData(float value) { Set(value, false); }
	void Set(float value, bool update = true) { mValue = value; if (update) Updated(); }
	float Get() const { return mValue; }
	static constexpr PropertyType Type = PropertyType::Float;

	static void Copy(const PropertyData& from, PropertyData& to)
	{
		const FloatPropertyData& afrom = (const FloatPropertyData&)from;
		FloatPropertyData& ato = (FloatPropertyData&)to;

		ato.Set(afrom.mValue, false);
	}

	float mValue;
};

struct BoolPropertyData : PropertyData
{
	BoolPropertyData() = default;
	BoolPropertyData(bool value) { Set(value, false); }
	void Set(bool value, bool update = true) { mValue = value; if (update) Updated(); }
	bool Get() const { return mValue; }
	static constexpr PropertyType Type = PropertyType::Bool;

	static void Copy(const PropertyData& from, PropertyData& to)
	{
		const BoolPropertyData& afrom = (const BoolPropertyData&)from;
		BoolPropertyData& ato = (BoolPropertyData&)to;

		ato.Set(afrom.mValue, false);
	}

	bool mValue;
};

struct FixedStringPropertyData : PropertyData
{
	FixedStringPropertyData() = default;
	FixedStringPropertyData(std::string& text) { Set(text, false); }
	FixedStringPropertyData(const char* text) { Set(text, false); }
	void Set(const std::string& text, bool update = true)
	{
		Set(text.c_str());
	}
	void Set(const char* text, bool update = true)
	{
		size_t len = strlen(text);
		if (len < FixedStringLength)
			strcpy(mText, text);
		else
		{
			assert(false); // TODO: error
			len = std::min(len, FixedStringLength - 1);
			strncpy(mText, text, len);
			mText[len] = 0;
		}

		if (update)
			Updated();
	}
	const char* Get() const { return mText; }
	static constexpr PropertyType Type = PropertyType::FixedString;

	static void Copy(const PropertyData& from, PropertyData& to)
	{
		const FixedStringPropertyData& afrom = (const FixedStringPropertyData&)from;
		FixedStringPropertyData& ato = (FixedStringPropertyData&)to;

		ato.Set(afrom.mText, false);
	}

	static const size_t FixedStringLength = 512; // Size is preferable?
	char mText[FixedStringLength] = { 0 };
};

#if 0
// (untested)
// eg. UIListBox or half of a UISelect (it needs names and ids, probably ids are secondary)
// this uses a fixed size array, but we can use std::vector<> now it's possible to implement copy functions (rather than relying on memcpy)
struct PropStringArray : PropBase
{
	//std::vector<PropFixedString> mStrings;
	PropStringArray(const size_t num)
		: mNum(num)
	{
		mBuf = new PropFixedString[num];
	}
	~PropStringArray()
	{
		delete[] mBuf;
	}
	PropFixedString* mBuf;
	size_t mNum;
};
#endif

void PropertyData_RegisterCopyFuncs();
void PropertyData_Copy(PropertyType type, const PropertyData* from, PropertyData* to, bool triggerUpdate = true);
size_t PropertyData_GetSize(PropertyType type); // handling platform padding from struct packing rules is the responsibility of the caller (eg. bool, bool, int)
