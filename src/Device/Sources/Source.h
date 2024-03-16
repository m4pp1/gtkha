#pragma once
#include "common.h"
#include "Device/BasicDeviceFactory.h"
#include "Util/ConfigFile.h"
#include "Worker.h"

class  ConfigFile;
class  Device;
struct Page;

// Source: produces Devices via Populate
class Source : public BasicDeviceFactory
{
public:
	Source(const ConfigFile::Section& configSection);

	void CreateDevicesFromConfig(std::vector<Device*>& outDevices);

	virtual const char* GetName() const override { return mConfigSection.m_name.c_str(); } // sneakily reusing section name as a source name
	const Page* GetPage() const { return mPage; }

	// synchronously populate list and fill data
	// Devices will be created using derived types CreateDevice() method
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) = 0;

protected:
	friend class Worker;

	virtual std::string Worker_Describe() const override { return GetName(); }

	const ConfigFile::Section& mConfigSection;
	const Page* mPage;
};
