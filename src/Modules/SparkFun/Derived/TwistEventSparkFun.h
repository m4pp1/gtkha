#pragma once
#include "common.h"
#include "Modules/SparkFun/Derived/EventSparkFun.h"

struct TwistEventSparkFunScriptDevice : public EventSparkFunScriptDevice
{
	static constexpr const char* Static_SourceName = "sfTwist";

	TwistEventSparkFunScriptDevice(DeviceFactory* owner) : EventSparkFunScriptDevice(owner) {}

	virtual THash GetType() const override { return 'sfTW'; }

	// vars
	std::string mTwistCmd;
};

class TwistEventSparkFunScriptSource : public EventSparkFunScriptSource
{
public:
	TwistEventSparkFunScriptSource(const SecretsReader& secretsConfig) : EventSparkFunScriptSource(secretsConfig) {}
	virtual Device* CreateDevice() override { return new TwistEventSparkFunScriptDevice(this); }

	virtual void InitDeviceFromINI(SparkFunScriptDevice* device, const ConfigFileSection& section) override
	{
		EventSparkFunScriptSource::InitDeviceFromINI(device, section);

		TwistEventSparkFunScriptDevice* eventDevice = (TwistEventSparkFunScriptDevice*)device;
		if (const char* cmd = section.GetValue("twistCmd"))
			eventDevice->mTwistCmd = cmd;
	}

protected:
	virtual void ProcessEvent(SparkFunScriptDevice* device, const char* token, const bool noisy)
	{
		TwistEventSparkFunScriptDevice* twistDevice = (TwistEventSparkFunScriptDevice*)device;
		const char* twistCmd = twistDevice->mTwistCmd.c_str();

		const char* scrollPrefix = "scroll:";

		if (!strncmp(token, scrollPrefix, strlen(scrollPrefix)))
		{
			const char* param = token + strlen(scrollPrefix);
			if (noisy) printf("scroll:%s\n", param);

			if (strlen(twistCmd))
			{
				std::string cmd = twistCmd;
				cmd.append(" ");
				cmd.append(param);

				int ret = Exec::Run(cmd.c_str(), !noisy);
				if (noisy)
					printf("SparkFunScriptSource: scroll: %s returned %d\n", cmd.c_str(), ret);
			}
		}
		else
			return EventSparkFunScriptSource::ProcessEvent(device, token, noisy);
	}
};
