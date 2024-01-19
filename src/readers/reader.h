#pragma once
#include "device/device.h"
#include "util/ConfigFile.h"
#include "page.h"

class Reader;

struct ReaderDevice : Device
{
	virtual bool Read(const ConfigFile::Section& section) = 0;
    virtual void Worker_UpdateState() = 0;

    Reader* mReader = nullptr; // TODO: this is the same pointer as the MessageHandler, but we don't have a common base yet
    Page mPage = Page::Num;
};

// TODO: probably Reader and Source can have a common baseclass, since they both derive from the same things
class Reader : public DeviceFactory, public MessageHandler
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
