#pragma once
#include "common.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Util/Exec.h"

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
	LCDEventSparkFunScriptSource(const SecretsReader& secretsConfig)
		: SparkFunScriptSource(secretsConfig)
	{
		gThis = this;

		Exec::RegisterBang("sparkfun_getlum", Bang_GetLum);
		Exec::RegisterBang("sparkfun_setlum", Bang_SetLum);
	}
	~LCDEventSparkFunScriptSource()
	{
		gThis = nullptr;
	}
	virtual Device* CreateDevice() override { return new LCDEventSparkFunScriptDevice(this); }

	virtual void RefreshDevice(SparkFunScriptDevice* device)
	{
		SparkFunScriptSource::RefreshDevice(device);

		mDevice = (LCDEventSparkFunScriptDevice*)device;
	}

	// called from: void SparkFunModule::Helper_ThreadCallback(const SparkFunState& state)
	static LCDEventSparkFunScriptDevice* Static_GetDevice()
	{
		if (gThis)
			return gThis->mDevice;
		return nullptr;
	}

	/*static void Static_SetText(const std::string& string)
	{
		if (gThis)
			gThis->SetText(string);
	}*/

private:
	// i guess we could register a define when a device is created that we can .ifdef filter off in the yaml
	static int Bang_GetLum(const char* args, Exec::TStringArray* outStrings)
	{
		// read value cached in our 'Device*' (no attempt has been made to ensure it's "valid" yet, caller doesn't handle that anyway)
		float lum = 0;
		if (gThis && gThis->mDevice)
			lum = gThis->mDevice->mValue.Get();

		// write to output
		char lumStr[64];
		sprintf(lumStr, "%.02f", lum);
		outStrings->push_back(lumStr);
		return 0;
	}

	static int Bang_SetLum(const char* args, Exec::TStringArray* outStrings)
	{
		// update cached value
		if (gThis && gThis->mDevice)
		{
			float value = atof(args);
			gThis->mDevice->mValue.Set(value);

			int id = gThis->mDevice->GetSparkFunID();
			// should Script have something like 'send event'? or maybe we bind our property somehow?
			bool ret = gThis->mModule->SetState("lcds", id, "value", args);
			return ret;
		}

		return 0;
	}

	/*void SetText(const std::string& string)
	{
		// void SparkFunModule::Helper_ThreadCallback(const SparkFunState& state)
	}*/

private:
	static LCDEventSparkFunScriptSource* gThis;
	// this is strictly a design violation: Sources were intended to be stateless
	LCDEventSparkFunScriptDevice* mDevice = nullptr;
};
