#pragma once
#include "common.h"
#include "device/device.h"
#include "worker.h"

class  ConfigFile;
class  Device;
struct Page;

// Source: produces Devices via Populate
class Source : public DeviceFactory
{
public:
	Source(const ConfigFile& config, const char* sectionName);

	void CreateDevicesFromConfig(const ConfigFile& config, std::vector<Device*>& outDevices);

	const char* GetName() const { return mSectionName; } // sneakily reusing section name as a source name
	const Page* GetPage() const { return mPage; }

	// synchronously populate list and fill data
	// Devices will be created using derived types CreateDevice() method
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) = 0;

protected:
	friend class Worker;

	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	virtual std::string Worker_Describe() const override { return mSectionName; }

	// callback fired on worker thread
	virtual bool Worker_QueueCallback(struct DeviceMessage& message, WorkerData& workerData) = 0;

	const char* mSectionName;
	const Page* mPage;
};
