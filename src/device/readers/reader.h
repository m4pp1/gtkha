#pragma once
#include "device/device.h"
#include "device/page.h"
#include "util/ConfigFile.h"

class Reader;

struct ReaderDevice : Device
{
	virtual bool Read(const ConfigFile::Section& section) = 0; // possible Read() moves to Reader too

    Page mPage = Page::Num;
};

// Reader: produces devices from ConfigFile
class Reader : public DeviceFactory
{
public:
    Reader(const char* sectionName)
        : mSectionName(sectionName)
    {
    }

    void LoadFromConfig(const ConfigFile& config, std::vector<ReaderDevice*>& outDevices);
    
    virtual void Worker_UpdateState(ReaderDevice* device) = 0;

private:
    const char* mSectionName;
};
