#pragma once
#include "common.h"
#include "Device/DeviceProperty.h"
#include "Worker.h"

struct DeviceMessage;
class  DeviceFactory;
struct Page;
struct UIState;

// Device instance
// - goal is that this is purely data, which is manipulated by their Owner
// - ui virtuals are the exception, possibly they move out later though there is some coupling with the data
struct Device
{
	//
	// constant data, set at startup
	//

	// unique identifiers, both should be set for commands, Source decides which to use
	int mIDInt;				// legacy ui idenfifier (TODO: deprecate)
	std::string mIniID;		// identifier used in ini file, populate matches against this
	std::string mSourceID;	// identifier used to send messages (non-unique on hue, needs type)

	std::string mPrettyName;// human readable name from device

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
		for(const DevicePropertyDef& def : defs)
		{
			DevicePropertyData data(&def); // ideally we wouldn't have a temporary here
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
		#if 0 
		// always retain the original mPrettyName, changing it just confuses matters
		// a quirk is in RefreshHandler::Worker_HandleMessage() for mReaderDevices[], to make the temp clone to copy from, but this doesn't need it either
		mPrettyName = srcDevice.mPrettyName;
		#endif
		mPage = srcDevice.mPage;
		mColumn = srcDevice.mColumn;
		mValid = true;

		for(size_t i = 0; i < mPropertyData.size(); ++i)
			mPropertyData[i].CopyDataFrom(srcDevice.mPropertyData[i]);
	}

	//
	// synchronous fetch/update ui state
	// for updates
	// - current ui state is passed in
	// - you update device state
	// - then change anything in ui state which needs updating
	//
	
	virtual void LogDescription() const {}
	virtual void CreateUIControls(UIState& uiState) = 0;
	virtual void GetUIState(UIState& uiState) const = 0;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) = 0;

	//
	// helper functions (useful in derived Device and DeviceFactory classes)
	// BasicDevice's enum impementation seem to hide these, requiring a Device:: qualifier to call them, or just use mPropertyData[] directly
	//

	const DevicePropertyData& Property(int propID) const { return mPropertyData[propID]; }
	DevicePropertyData& Property(int propID) { return mPropertyData[propID]; }
};
