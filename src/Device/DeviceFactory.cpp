#include "Device/DeviceFactory.h"
#include "Device/Device.h"

Device* DeviceFactory::CreateDevice()
{
    return new Device(this, mDefs);
}
