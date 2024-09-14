#pragma once
#include "common.h"
#include "Device/Device.h"

struct BasicDevice : Device
{
public:
    BasicDevice(DeviceFactory* owner) : Device(owner) {}

	BoolPropertyData  mEnabled = BoolPropertyData(false);
	FloatPropertyData mValue   = FloatPropertyData(0.0f);

    virtual THash GetType() const override { return 'DBAS'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        Device::Reflect(data);
        _Add(data, "enabled", &mEnabled, PropertyDef::Flag_Script | PropertyDef::Flag_ScriptMandatory);
        _Add(data, "value",   &mValue,   PropertyDef::Flag_Script | PropertyDef::Flag_ScriptMandatory);
    }
};
