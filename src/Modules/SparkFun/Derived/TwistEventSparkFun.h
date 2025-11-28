#pragma once
#include "common.h"
#include "Modules/SparkFun/Derived/EventSparkFun.h"

struct TwistEventSparkFunScriptDevice : public EventSparkFunScriptDevice
{
	TwistEventSparkFunScriptDevice(DeviceFactory* owner) : EventSparkFunScriptDevice(owner) {}

	virtual THash GetType() const override { return 'sfTW'; }
};

class TwistEventSparkFunScriptSource : public EventSparkFunScriptSource
{
public:
	TwistEventSparkFunScriptSource(const SecretsReader& secretsConfig) : EventSparkFunScriptSource(secretsConfig) {}
	virtual Device* CreateDevice() override { return new TwistEventSparkFunScriptDevice(this); }
};
