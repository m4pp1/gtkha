#pragma once
#include "common.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Util/Exec.h"

struct EventSparkFunScriptDevice : public SparkFunScriptDevice
{
	EventSparkFunScriptDevice(DeviceFactory* owner) : SparkFunScriptDevice(owner) {}

	virtual void Reflect(Reflectable::Data& data) const override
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
	std::string mTwistCmd;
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
		// ideally we'd be able to move this (and the parsing logic) down, eg. ParseEvent()
		if (const char* cmd = section.GetValue("twistCmd"))
			eventDevice->mTwistCmd = cmd;
	}

	virtual void RefreshDevice(SparkFunScriptDevice* device) override
	{
		EventSparkFunScriptDevice* buttonScriptDevice = (EventSparkFunScriptDevice*)device;
		const char* events = buttonScriptDevice->mEvents.Get();
		const char* clickCmd = buttonScriptDevice->mClickCmd.c_str();
		const char* twistCmd = buttonScriptDevice->mTwistCmd.c_str();
		const char* nodeName = "plap"; // TODO: do we actually need anything here

		if (strlen(events))
		{
			// is an event source, eg. buttons,twists
			if (!strcmp(events, "none"))
			{
			}
			else // should really be checking for "clicked", other things can also happen
			{
				printf("%s/%s: got %s\n", nodeName, buttonScriptDevice->mName.Get(), events);

				// copy the buffer so we can corrupt it with strtok()
				FixedStringPropertyData eventsCopy(buttonScriptDevice->mEvents);
				char* nonConstEvents = const_cast<char*>(eventsCopy.Get());

				const char delimit[] = "|";
				char* state;
				for(char* token = strtok_r(nonConstEvents, delimit, &state); token; token = strtok_r(nullptr, delimit, &state))
				{
					const char* scrollPrefix = "scroll:";
					bool noisy = false;

					if (!strcmp(token, "clicked"))
					{
						const char* cmd = clickCmd;
						if (strlen(cmd))
						{
							int ret = Exec::Run(cmd, !noisy);
							if (noisy)
								printf("SparkFunUILayoutNode: clicked: %s returned %d\n", cmd, ret);
						}
					}
					else if (!strncmp(token, scrollPrefix, strlen(scrollPrefix)))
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
								printf("SparkFunUILayoutNode: scroll: %s returned %d\n", cmd.c_str(), ret);
						}
					}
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
};
