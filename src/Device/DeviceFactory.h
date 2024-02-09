#pragma once
#include "common.h"
#include "Device/DeviceProperty.h"
#include "Worker.h"

class  Device;

// DeviceFactory is responsible for setup/update of Devices
// - it shouldn't *keep* pointers to these, but may be passed pointers to do work on them
// - ie. all Device payload goes here
class DeviceFactory : public MessageHandler
{
public:
	DeviceFactory() {}

	// create Device of suitable type with uninitialised data
	virtual Device* CreateDevice() = 0; // TODO: public CreateDevice() which calls internal virtual version and sets device->mHandler

protected:
	TDevicePropertyDefArray mDefs;
};
