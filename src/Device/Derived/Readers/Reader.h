#pragma once
#include "Device/BaseClasses/DeviceFactory.h"
#include "Device/BaseClasses/DeviceUI.h"
#include "Util/Config/HNode.h" // doesn't strictly need to be here, but will reduce the number of places we need to include it

#define READER_SERIALIZE_PROPERTIES

// Reader: produces devices from ConfigFile
class Reader : public DeviceFactory
{
public:
	Reader(const char* sectionName)
		: mSectionName(sectionName)
	{
	}

	virtual const char* GetName() const override { return mSectionName; }

	Device* CreateDeviceFromHNode(const HNode& deviceNode);
	
protected:
	friend class RefreshThread;
	virtual bool Read(const HNode& deviceNode, Device* device) = 0;
	virtual void Worker_UpdateState(Device* device) = 0;

private:
	const char* mSectionName;
	int mNextID = 0;
};
