#include "Device/BasicDevice.h"

TDevicePropertyDefArray BasicDevice::gDefs;

void BasicDevice::Static_InitGlobalDefs()
{
    gDefs.resize((int)EPropID::Num);
    gDefs[(int)EPropID::Enabled] = DevicePropertyDef("enabled", DevicePropertyDef::EType::Bool);
    gDefs[(int)EPropID::Value]   = DevicePropertyDef("value",   DevicePropertyDef::EType::Float);
}
