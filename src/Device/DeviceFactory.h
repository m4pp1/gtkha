#pragma once
#include "common.h"
#include "Device/DeviceProperty.h"
#include "Worker.h"

class  Device;
class  DeviceUI;

// DeviceFactory is responsible for setup/update of Devices
// - it shouldn't *keep* pointers to these, but may be passed pointers to do work on them
// - ie. all Device payload goes here
class DeviceFactory : public MessageHandler
{
public:
	DeviceFactory() {}

	Device* CreateDevice();
	virtual DeviceUI* CreateDeviceUI(Device* device) = 0; // i don't like this, but something needs to couple the classes for now
	virtual const char* GetName() const = 0;
	virtual bool NeedsSyncUpdate() { return false; } // possibly a hack, if we could update factories at different frequencies we could improve this

	virtual std::string Worker_Describe() const override { return GetName(); }

protected:
	TDevicePropertyDefArray mDefs;
};
