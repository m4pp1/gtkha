#pragma once
#include "common.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/SparkFun/SparkFunModule.h"

struct TempEventSparkFunScriptDevice : public SparkFunScriptDevice
{
	static constexpr const char* Static_SourceName = "sfTemp";

	TempEventSparkFunScriptDevice(DeviceFactory* owner) : SparkFunScriptDevice(owner) {}

	virtual THash GetType() const override { return 'sfTE'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		SparkFunScriptDevice::Reflect(data);
		_Add(data, "value",  &mValue,  PropertyDef::Flag_Script); 
	}

	// properties
	FloatPropertyData mValue;
};

class TempEventSparkFunScriptSource : public SparkFunScriptSource
{
public:
	TempEventSparkFunScriptSource(const SecretsReader& secretsConfig) : SparkFunScriptSource(secretsConfig) {}
	virtual Device* CreateDevice() override { return new TempEventSparkFunScriptDevice(this); }

	virtual void RefreshDevice(SparkFunScriptDevice* device) override
	{
		SparkFunScriptSource::RefreshDevice(device);

		TempEventSparkFunScriptDevice* eventDevice = (TempEventSparkFunScriptDevice*)device;

		char tempText[256];
		sprintf(tempText, "%.02fc", eventDevice->mValue.Get());

		SparkFunState& state = mModule->GetMutableState();
		state.mTempText = tempText;
	}
};
