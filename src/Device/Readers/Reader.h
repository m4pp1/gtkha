#pragma once
#include "Device/Device.h"
#include "Device/DeviceFactory.h"
#include "Util/ConfigFile.h"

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

	void CreateDevicesFromConfig(const ConfigFile& config, std::vector<Device*>& outDevices);
	
	static void Static_SplitName(const std::string& sectionName, std::string& reader, int& column);
	Device* CreateDeviceFromSection(const ConfigFile::Section& section, int column);
	
protected:
	friend class RefreshHandler;
	virtual bool Read(const ConfigFile::Section& section, Device* device) = 0;
	virtual void Worker_UpdateState(Device* device) = 0;

private:
	const char* mSectionName;
	int mNextID = 0;
};
