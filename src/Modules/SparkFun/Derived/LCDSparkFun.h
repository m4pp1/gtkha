#pragma once
#include "common.h"
#include "Modules/SparkFun/SparkFunSources.h"

struct LCDEventSparkFunScriptDevice : public SparkFunScriptDevice
{
	LCDEventSparkFunScriptDevice(DeviceFactory* owner) : SparkFunScriptDevice(owner) {}

	virtual THash GetType() const override { return 'sfLC'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		SparkFunScriptDevice::Reflect(data);
		_Add(data, "value",  &mValue,  PropertyDef::Flag_Script); 
		_Add(data, "text",   &mText,   PropertyDef::Flag_Script); 
	}

	// properties
	FloatPropertyData mValue; // tbh 'bri' would be more sensible
	FixedStringPropertyData mText;
};

class LCDEventSparkFunScriptSource : public SparkFunScriptSource
{
public:
	LCDEventSparkFunScriptSource(const SecretsReader& secretsConfig) : SparkFunScriptSource(secretsConfig) { }
	virtual Device* CreateDevice() override { return new LCDEventSparkFunScriptDevice(this); }

	/*static void Static_SetText(const std::string& string)
	{
		if (gThis)
			gThis->SetText(string);
	}*/

private:
	/*void SetText(const std::string& string)
	{
		// void SparkFunModule::Helper_ThreadCallback(const SparkFunState& state)
	}*/
};
