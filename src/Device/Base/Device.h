#pragma once
#include "common.h"
#include "Property/Reflectable.h"

struct DeviceMessage;
class  DeviceFactory;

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

	#if 0 // don't implement GetType() to keep us pure virtual
	virtual THash GetType() const override { return 'DDEV'; }
	#endif
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		const int labelFlags = 
			PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText |
			PropertyDef::Flag_Script | PropertyDef::Flag_ScriptMandatory | 
			// retain the original name, changing it just confuses matters.
			// a quirk is in RefreshHandler::Worker_HandleMessage() for mReaderDevices[], to make the temp clone to copy from, but this doesn't need it either
			PropertyDef::Flag_DontRefreshCopy;

		_Add(data, "label", &mName, labelFlags); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		_Add(data, "sizex", &mSizeX);
		_Add(data, "sizey", &mSizeY);
	}

	bool mValid = false;

	Device(DeviceFactory* owner)
		: mOwner(owner)
	{
	}

	//
	//
	//

	virtual void LogDescription() const {}

	//
	// refresh mechanism
	//

	const bool IDMatches(const Device* other) const
	{
		// handle: ends ...
		const char* ellipsis = "...";
		const char* myID = mIniID.c_str();
		const char* myIDEllipsis = myID + strlen(myID) - strlen(ellipsis);
		if (myIDEllipsis >= myID && !strcmp(myIDEllipsis, ellipsis))
		{
			const char* otherID = other->mIniID.c_str();
			bool match = !strncmp(myID, otherID, myIDEllipsis - myID); // comparison terminates at '\0'
			return match;
		}
		else
		{
			// handle: general case
			return mIniID == other->mIniID;
		}
	}

	// hack: 
	// - since the delay between refresh data being fetched and applied can be noticable,
	//   data which is updated at a high frequency might have gone stale.
	// - this method will be called on the source device, just before it is the param
	//   for the dest device's RefreshFrom() method
	// - anything you do here must be very quick, as this runs on the main thread
	virtual void PreRefresh() {}

	virtual void RefreshFrom(const Device& srcDevice)
	{
		mIDInt = srcDevice.mIDInt;
		//mIniID = srcDevice.mIniID; << there's no need to copy this, and doing so would break IDMatches()
		mSourceID = srcDevice.mSourceID;
		mValid = true;

		const Reflectable::TypeInfo& data = GetReflectionData(); // cache this?
		for(const PropertyDef& def : data.mDefs)
		{
			if (def.mFlags & PropertyDef::Flag_DontRefreshCopy)
				continue;

			const PropertyData* srcData = srcDevice.GetPropDataFor(def);
			PropertyData* dstData = GetPropDataFor(def);
			PropertyData_Copy(def.mType, srcData, dstData);
		}
	}
};
