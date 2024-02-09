#pragma once
#include "common.h"
#include "Device/DeviceFactory.h"

class BasicDeviceFactory : public DeviceFactory
{
public:
    static constexpr int Prop_Enabled = 0;
    static constexpr int Prop_Value   = 1;
    static constexpr int BasicProp_Num     = 2;

    BasicDeviceFactory()
    {
        mDefs.resize(BasicProp_Num);
        mDefs[Prop_Enabled] = DevicePropertyDef("enabled", DevicePropertyDef::EType::Bool);
        mDefs[Prop_Value]   = DevicePropertyDef("value",   DevicePropertyDef::EType::Float);
    }
};
