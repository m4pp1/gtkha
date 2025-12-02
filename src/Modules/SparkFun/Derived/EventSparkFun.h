#pragma once
#include "common.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Util/Exec.h"

struct EventSparkFunScriptDevice : public SparkFunScriptDevice
{
	EventSparkFunScriptDevice(DeviceFactory* owner) : SparkFunScriptDevice(owner) {}

	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		SparkFunScriptDevice::Reflect(data);
		_Add(data, "events", &mEvents, PropertyDef::Flag_Script);
		_Add(data, "flag",   &mFlag,   PropertyDef::Flag_Script); 
	}

	// properties
	FixedStringPropertyData mEvents;
	BoolPropertyData mFlag;

	// vars
	std::string mClickCmd;
};

class EventSparkFunScriptSource : public SparkFunScriptSource
{
public:
	EventSparkFunScriptSource(const SecretsReader& secretsConfig) : SparkFunScriptSource(secretsConfig) {}

	// something needs to initiate the reading of mClickCmd and mTwistCmd
	virtual void InitDeviceFromINI(SparkFunScriptDevice* device, const ConfigFileSection& section) override
	{
		SparkFunScriptSource::InitDeviceFromINI(device, section);

		EventSparkFunScriptDevice* eventDevice = (EventSparkFunScriptDevice*)device;
		if (const char* cmd = section.GetValue("clickCmd"))
			eventDevice->mClickCmd = cmd;
	}

	virtual void RefreshDevice(SparkFunScriptDevice* device) override
	{
		EventSparkFunScriptDevice* buttonScriptDevice = (EventSparkFunScriptDevice*)device;
		const char* events = buttonScriptDevice->mEvents.Get();

		if (strlen(events))
		{
			// is an event source, eg. buttons,twists
			if (!strcmp(events, "none"))
			{
			}
			else // should really be checking for "clicked", other things can also happen
			{
				printf("%s/%s: got %s\n", GetName(), buttonScriptDevice->mName.Get(), events);

				// copy the buffer so we can corrupt it with strtok()
				FixedStringPropertyData eventsCopy(buttonScriptDevice->mEvents);
				char* nonConstEvents = const_cast<char*>(eventsCopy.Get());

				const char delimit[] = "|";
				char* state;
				for(char* token = strtok_r(nonConstEvents, delimit, &state); token; token = strtok_r(nullptr, delimit, &state))
				{
					bool noisy = false;
					ProcessEvent(device, token, noisy);
				}
			}
		}
		#if 0
		else
		{
			// is some other kind of source
			printf("flag:%d value:%.02f text:%s\n", buttonScriptDevice->mFlag.Get(), buttonScriptDevice->mValue.Get(), buttonScriptDevice->mText.Get());
		}
		#endif
	}

protected:
	virtual void ProcessEvent(SparkFunScriptDevice* device, const char* token, const bool noisy)
	{
		EventSparkFunScriptDevice* eventDevice = (EventSparkFunScriptDevice*)device;
		if (!strcmp(token, "clicked"))
		{
			const char* clickCmd = eventDevice->mClickCmd.c_str();
			const char* cmd = clickCmd;
			if (strlen(cmd))
			{
				int ret = Exec::Run(cmd, !noisy);
				if (noisy)
					printf("SparkFunScriptSource: clicked: %s returned %d\n", cmd, ret);
			}
		}
	}
};
