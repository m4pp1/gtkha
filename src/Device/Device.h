#pragma once
#include "common.h"
#include "Property/PropertyDef.h"

struct DeviceMessage;
class  DeviceFactory;
struct UIState;

// Device instance
// - goal is that this is purely data, which is manipulated by their Owner
struct Device : Reflectable
{
	//
	// constant data, set at startup
	//

	// unique identifiers, both should be set for commands, Source decides which to use
	int mIDInt = 0;			// legacy ui idenfifier (TODO: deprecate)
	std::string mIniID;		// identifier used in ini file, populate matches against this
	std::string mSourceID;	// identifier used to send messages (non-unique on hue, needs type)

	DeviceFactory* mOwner = nullptr;

	//
	// dynamic data
	//

	FixedStringPropertyData mName;
	IntPropertyData         mSizeX = IntPropertyData(-1);
	IntPropertyData         mSizeY = IntPropertyData(-1);

    virtual THash GetType() const override { return 'DDEV'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		const int labelFlags = 
			PropertyDef::Flag_Mandatory | PropertyDef::Flag_ParseText |
			PropertyDef::Flag_Script | PropertyDef::Flag_ScriptMandatory;

        data.Add(PropertyDef("label", PropertyType::FixedString, offsetof(Device, mName),  sizeof(mName ), labelFlags )); // TODO: text is 'label' for legacy reasons. decide on either Name or label
        data.Add(PropertyDef("sizex", PropertyType::Int,         offsetof(Device, mSizeX), sizeof(mSizeX)));
        data.Add(PropertyDef("sizey", PropertyType::Int,         offsetof(Device, mSizeY), sizeof(mSizeY)));
    }

	bool mValid = false;

	Device(DeviceFactory* owner)
		: mOwner(owner)
	{
	}

	//
	// refresh mechanism
	//

	virtual void RefreshFrom(const Device& srcDevice)
	{
		mIDInt = srcDevice.mIDInt;
		mIniID = srcDevice.mIniID;
		mSourceID = srcDevice.mSourceID;
		mValid = true;

		const PropReflectData& data = GetReflectionData(); // cache this?
		for(const PropertyDef& def : data.mDefs)
		{
			if (def.mName == "label")
			{
				// retain the original Prop_Name, changing it just confuses matters
				// a quirk is in RefreshHandler::Worker_HandleMessage() for mReaderDevices[], to make the temp clone to copy from, but this doesn't need it either
				// TODO: by index is not good, this should be a property id check, even if that means we have to move this method to .cpp
				continue;
			}

			// we could do with some helpers for this
			// note: similar pointer maths in GetPropDefFor()
			PropertyData* srcData = (PropertyData*) ((char*)&srcDevice + def.mOffset);
			PropertyData* dstData = (PropertyData*) ((char*)this       + def.mOffset);
			PropertyData_Copy(def.mType, srcData, dstData);
		}
	}
};
