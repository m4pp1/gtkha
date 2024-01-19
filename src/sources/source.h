#pragma once
#include "common.h"
#include "device/device.h"
#include "worker.h"
#include "page.h"

class  ConfigFile;
class  Device;

// Source of Devices
class Source : public MessageHandler, public DeviceFactory
{
public:
	Source(const ConfigFile& config, const char* sectionName);

	const char* GetName() const { return mSectionName; } // sneakily reusing section name as a source name
	virtual Page GetPage() const = 0;

	// synchronously populate list and fill data
	// Devices will be created using derived types CreateDevice() method
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) = 0;

protected:
	friend class Worker;

	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;

	// callback fired on worker thread
	virtual bool Worker_QueueCallback(struct DeviceMessage& message, WorkerData& workerData) = 0;

	const char* mSectionName;
};
