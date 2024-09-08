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
        data.Add(PropertyDef("enabled", PropertyType::Bool,  offsetof(BasicDevice, mEnabled), sizeof(mEnabled)));
        data.Add(PropertyDef("value",   PropertyType::Float, offsetof(BasicDevice, mValue),   sizeof(mValue)));
    }
};
