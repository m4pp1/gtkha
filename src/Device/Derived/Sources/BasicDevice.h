#pragma once
#include "common.h"
#include "Device/BaseClasses/Device.h"

// It's not strictly necessary for Source to use BasicDevice, nor for BasicDevice to be used by a Source, but that generally is the case
struct BasicDevice : Device
{
public:
	BasicDevice(DeviceFactory* owner) : Device(owner) {}

	BoolPropertyData  mEnabled = BoolPropertyData(false);
	FloatPropertyData mValue   = FloatPropertyData(0.0f);

	virtual THash GetType() const override { return 'DBAS'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		_Add(data, "enabled", &mEnabled, PropertyDef::Flag_Script | PropertyDef::Flag_ScriptMandatory);
		_Add(data, "value",   &mValue,   PropertyDef::Flag_Script | PropertyDef::Flag_ScriptMandatory);
	}

	virtual void LogDescription() const override
	{
		printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
			mIDInt, mIniID.c_str(), mSourceID.c_str(), mName.mText, 
			mEnabled.mValue,
			mValue.mValue);
	}
};
