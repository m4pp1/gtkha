#pragma once
#include "common.h"
#include "Modules/SparkFun/Derived/EventSparkFun.h"

struct ButtonEventSparkFunScriptDevice : public EventSparkFunScriptDevice
{
	static constexpr const char* Static_SourceName = "sfButton";

	ButtonEventSparkFunScriptDevice(DeviceFactory* owner) : EventSparkFunScriptDevice(owner) {}

	virtual THash GetType() const override { return 'sfBU'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		EventSparkFunScriptDevice::Reflect(data);
		_Add(data, "bri",    &mBri,    PropertyDef::Flag_Script); 
	}

	// properties
	FloatPropertyData mBri;
};

class ButtonEventSparkFunScriptSource : public EventSparkFunScriptSource
{
public:
	ButtonEventSparkFunScriptSource(const SecretsReader& secretsConfig) : EventSparkFunScriptSource(secretsConfig) {}
	virtual Device* CreateDevice() override { return new ButtonEventSparkFunScriptDevice(this); }
};
