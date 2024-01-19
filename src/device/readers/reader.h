#pragma once
#include "device/device.h"
#include "device/page.h"
#include "util/ConfigFile.h"

class Reader;

struct ReaderDevice : Device
{
};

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
	virtual bool Read(const ConfigFile::Section& section, ReaderDevice* device) = 0;
    virtual void Worker_UpdateState(ReaderDevice* device) = 0;

private:
    const char* mSectionName;
};
