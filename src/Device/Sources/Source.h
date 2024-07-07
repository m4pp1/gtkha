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
	Source(const char* name, const ConfigFile& secretsConfig);

	Device* CreateDeviceFromSection(const ConfigFile::Section& section, const Page* page, int column);

	virtual const char* GetName() const override { return mName; }

	// synchronously populate list and fill data
	// Devices will be created using derived types CreateDevice() method
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) = 0;

protected:
	friend class Worker;

	const char* mName;
};
