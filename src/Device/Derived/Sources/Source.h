#pragma once
#include "common.h"
#include "Device/BaseClasses/DeviceFactory.h"
#include "Util/Config/SecretsReader.h"

struct DeviceMessageWorkerData;
class  HNode;
class  Device;

// Source: produces Devices via Populate
class Source : public DeviceFactory
{
public:
	Source(const char* name, const SecretsReader& secretsConfig);

	Device* CreateDeviceFromHNode(const HNode& deviceNode);

	virtual const char* GetName() const override { return mName; }

	// synchronously populate list and fill data
	// Devices will be created using derived types CreateDevice() method
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) = 0;

protected:
	friend class MessageWorker;

	const char* mName;
};
