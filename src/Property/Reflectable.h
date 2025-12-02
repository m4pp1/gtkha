#pragma once
#include "common.h"
#include "Property/PropertyDef.h"
#include <cstddef> // for offsetof()

// hash for uniquely identifying Reflectable classes
typedef unsigned int THash;
inline std::string FourCC(THash type)
{
	char text[5];
	text[0] = (type >> 24);
	text[1] = (type >> 16) & 0xff;
	text[2] = (type >> 8)  & 0xff;
	text[3] = (type >> 0)  & 0xff;
	text[4] = 0;
	return std::string(text);
}

// struct which can be reflected
// - per-instance data can be stored in 'PropertyData' members in derived classes
// - per-class 'def'initions of those members are _Add()ed in derived Reflect() implementations
// note
// - we implement virtual methods (so has a vtable overhead), as there are fewer Reflectable derived classes than there are instantiations of Reflectable.
//   while this could be accomplished without the requirement that reflectable things derive this, it's not that restrictive and is convenient to use.
struct Reflectable
{
	struct TypeInfo;

	virtual ~Reflectable() {}
	static void Static_Done();


	// derived classes must implement these (rename GetType() to GetReflectableType()?)
	virtual THash GetType() const = 0; // reflectable types are extensible. return a unique FourCCs (will trigger -Wmultichar)
	virtual void Reflect(TypeInfo& reflect) const = 0; // call _Add() for members you want reflected. for dynamic rules, see DynamicIsMandatoryPropertyStillMandatory()

	// derived classes may implement these
	// - when parsing a reflectables properties (using *cached* reflection data), 
	//   it's sometimes useful to have control over whether properties are still mandatory
	//   after the main parsing has completed (eg. if one property is set, another is no longer mandatory).
	// - it is the responsibility of the caller of this function to check it was mandatory in the first place.
	virtual bool DynamicIsMandatoryPropertyStillMandatory(const PropertyDef& def) const { return true; }


	// Reflect() implementations can call [conceptually: protected]
	// - _Add(data, "label", &mName, labelFlags);
	// untested with multiple inheritance where we aren't the first parent, and subsequent 'this' offsetting
	template<typename T>
	void _Add(TypeInfo& typeInfo, const char* name, const T* propertyData, int flags = 0) const
	{
		static_assert(std::is_base_of<PropertyData, T>()); // only support PropertyData derived types (but not PropertyData itself)
		int offset = GetPropOffset(propertyData);
		typeInfo.mDefs.push_back(PropertyDef(name, T::Type, offset, flags));
	}

	// reflection data accessor
	// - internally caches data using a static map with 'GetType()' return value used as the key
	const TypeInfo& GetTypeInfo() const;

	// property definition lookup
	// required for bindings
	// propBase should be a member inside 'this'
	const PropertyDef* GetPropDefFor(const PropertyData* propBase) const;

	int GetPropOffset(const PropertyData* propBase) const
	{
		return (char*)propBase - (char*)this;
	}

	// simple abstraction of pointer maths
	PropertyData* GetPropDataFor(const PropertyDef& def)
	{
		return (PropertyData*)((char*)this + def.mOffset);
	}
	const PropertyData* GetPropDataFor(const PropertyDef& def) const
	{
		return (const PropertyData*)((char*)this + def.mOffset);
	}

	// typesafe property data lookup
	template<typename T>
	T* GetPropDataFor(const PropertyDef& def)
	{
		static_assert(std::is_base_of<PropertyData, T>());
		if (def.mType == T::Type)
		{
			const char* base = (const char*)this;
			return (T*)(base + def.mOffset);
		}
		assertm(false, "GetPropDataFor(%s) requested type %d but def.mType %d\n", def.mName, T::Type, def.mType);
		return nullptr;
	}

	// per-class (ie. per fourcc returned by GetType(), not per-instance) reflection data
	struct TypeInfo
	{
		typedef std::vector<PropertyDef> TDefArray;
		TDefArray mDefs;

		const PropertyDef* Find(const char* name, const bool bAssert = true) const
		{
			for(const PropertyDef& def : mDefs)
				if (!strcmp(def.mName, name))
					return &def;
			assertm(!bAssert, "Find() failed");
			return nullptr;
		}

		PropertyDef* Find(const char* name)
		{
			const TypeInfo* constThis = (const TypeInfo*)this;
			const PropertyDef* constResult = constThis->Find(name);
			return const_cast<PropertyDef*>(constResult);
		}

		void Log() const
		{
			for(const PropertyDef& def : mDefs)
				printf("%s %d\n", def.mName, def.mOffset);
		}
	};
};
