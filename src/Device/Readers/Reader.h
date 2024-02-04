#pragma once
#include "Device/Device.h"
#include "Device/DeviceFactory.h"
#include "util/ConfigFile.h"

class Reader;

// Reader: produces devices from ConfigFile
class Reader : public DeviceFactory
{
public:
    Reader(const char* sectionName)
        : mSectionName(sectionName)
    {
    }

	void CreateDevicesFromConfig(const ConfigFile& config, std::vector<Device*>& outDevices);
    
protected:
	friend class RefreshHandler;
	virtual bool Read(const ConfigFile::Section& section, Device* device) = 0;
    virtual void Worker_UpdateState(Device* device) = 0;

private:
    const char* mSectionName;
};
