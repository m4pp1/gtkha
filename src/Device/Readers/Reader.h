#pragma once
#include "Device/Device.h"
#include "Device/DeviceFactory.h"
#include "Util/ConfigLoader.h"

#define READER_SERIALIZE_PROPERTIES

class Reader;

// Reader: produces devices from ConfigFile
class Reader : public DeviceFactory
{
public:
	Reader(const char* sectionName)
		: mSectionName(sectionName)
	{
	}

	virtual const char* GetName() const override { return mSectionName; }

	Device* CreateDeviceFromSection(const ConfigLoader& loader, const Page* page, int column);
	
protected:
	friend class RefreshHandler;
	virtual bool Read(const ConfigLoader& loader, Device* device) = 0;
	virtual void Worker_UpdateState(Device* device) = 0;

private:
	const char* mSectionName;
	int mNextID = 0;
};
