#pragma once
#include "device/device.h"
#include "device/page.h"
#include "util/ConfigFile.h"

class Reader;

struct ReaderDevice : Device
{
	virtual bool Read(const ConfigFile::Section& section) = 0;
    virtual void Worker_UpdateState() = 0;

    Page mPage = Page::Num;
};

// TODO: since Reader and Source have a common baseclass, we can probably move more behaviour there
class Reader : public DeviceFactory
{
public:
    Reader(const char* sectionName)
        : mSectionName(sectionName)
    {
    }

    void LoadFromConfig(const ConfigFile& config, std::vector<ReaderDevice*>& outDevices);

private:
    const char* mSectionName;
};
