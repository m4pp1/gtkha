#pragma once
#include "common.h"
#include "Property/PropertyData.h"
#include "Worker.h"

struct DeviceMessage;
class  DeviceFactory;
struct Page;
struct UIState;

// Device instance
// - goal is that this is purely data, which is manipulated by their Owner
struct Device
{
	//
	// constant data, set at startup
	//

	// unique identifiers, both should be set for commands, Source decides which to use
	int mIDInt = 0;			// legacy ui idenfifier (TODO: deprecate)
	std::string mIniID;		// identifier used in ini file, populate matches against this
	std::string mSourceID;	// identifier used to send messages (non-unique on hue, needs type)

	const Page* mPage = nullptr;
	static const int MaxColumns = 2;
	int mColumn = 0;

	DeviceFactory* mOwner = nullptr;

	//
	// dynamic data
	//

	const TDevicePropertyDefArray& mPropertyDefs;
	TDevicePropertyDataArray mPropertyData;

	bool mValid = false;

	Device(DeviceFactory* owner, const TDevicePropertyDefArray& defs)
		: mOwner(owner)
		, mPropertyDefs(defs)
	{
		for(const PropertyDef& def : defs)
		{
			PropertyData data(&def); // ideally we wouldn't have a temporary here
			mPropertyData.push_back(data);
		}
	}

	//
	// refresh mechanism
	//

	virtual void RefreshFrom(const Device& srcDevice)
	{
		mIDInt = srcDevice.mIDInt;
		mIniID = srcDevice.mIniID;
		mSourceID = srcDevice.mSourceID;
		mPage = srcDevice.mPage;
		mColumn = srcDevice.mColumn;
		mValid = true;

		// start at 1, to retain the original Prop_Name, changing it just confuses matters
		// a quirk is in RefreshHandler::Worker_HandleMessage() for mReaderDevices[], to make the temp clone to copy from, but this doesn't need it either
		// TODO: by index is not good, this should be a property id check, even if that means we have to move this method to .cpp
		const int FirstProperty = 1;
		for(size_t i = FirstProperty; i < mPropertyData.size(); ++i)
			mPropertyData[i].CopyDataFrom(srcDevice.mPropertyData[i]);
	}

	//
	// helper functions (useful in derived Device and DeviceFactory classes)
	//

	const PropertyData& Property(int propID) const { return mPropertyData[propID]; }
	PropertyData& Property(int propID) { return mPropertyData[propID]; }
};
