#include "Device/BasicDevice.h"

TDevicePropertyDefArray BasicDevice::gDefs;

void BasicDevice::Static_InitGlobalDefs()
{
    gDefs.resize(Prop_Num);
    gDefs[Prop_Enabled] = DevicePropertyDef("enabled", DevicePropertyDef::EType::Bool);
    gDefs[Prop_Value]   = DevicePropertyDef("value",   DevicePropertyDef::EType::Float);
}
