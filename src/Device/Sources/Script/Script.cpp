#include "Device/Sources/Script/Script.h"
#include "Device/DeviceMessage.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Curl.h"
#include "Util/JsonBuf.h"
#include "Util/CRC32.h"
#include "Worker.h"

//
//
//

void ScriptDeviceUI::GetUIState(UIState& uiState) const
{
	BasicDeviceUI::GetUIState(uiState);

	// read properties
	const bool hasValue = Property(ScriptSource::Prop_HasValue).GetBool();

	// update ui
	if (mDevice->mValid)
	{
    	UISlider& uiSlider = GetUIValueSlider(uiState);
		uiSlider.mVisible &= hasValue;
	}
}

void ScriptDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
	BasicDeviceUI::UIStateChanged(controlID, uiState, message);
}

//
//
//

ScriptSource::ScriptSource(const SecretsReader& secretsConfig, const ConfigFileSection& scriptConfig)
	: Source("script", secretsConfig) // TODO: tbh we could probably set this correctly, rather than overriding GetName()
{
 	mDefs.resize(Prop_Num);
	mDefs[Prop_HasValue] = PropertyDef("hasValue", true);

    // it's probably sane to know the available properties at this point, so we need to run the script
    // in practice we only need the first line; the comment line

	if (const char* script = scriptConfig.GetValue("script"))
	{
		mScript = script;

		// TODO: 
		// - ScriptSource derives Source which derives BasicDeviceFactory 
		//   so is working on the shonky assumption that we have the defs defined in that constructor, and also that they are in that order
		// - possibly we should instead be trying to match ours against that?
		//   if we just stored off property indices in this loop, then we can map them in the actual value read in Worker_Populate()
		//   then they'll be available in our GetUIState() impl which calls the base version
		//mDefs.clear(); << if we do create our own Defs, then HasValue is redundant
		// we probably need some context as to whether we're being created in a grid or a gutter, ie. do we *need* two controls
		
		std::string list = mScript + " list"; // -list or list?
		if (FILE* pipe = popen(list.c_str(), "r"))
		{
			char buf[256];
			if (fgets(buf, sizeof(buf), pipe) && strlen(buf) > 1) // TODO: copy this back to Selects::Worker_UpdateState()
			{
				const char delimit[] = ",";

				buf[strlen(buf)-1] = 0; // remove \n

				assert(buf[0] == '#');
				char* token = strtok(&buf[1], delimit);
				int propertyIndex = 0;
				while(token)
				{
					PropertyDef::EType type = PropertyDef::EType::Num;
					char* name = token;
					char* typeString = strchr(name, ':');
					if (typeString)
					{
						*typeString++ = 0;

						if (!strcmp(typeString, "bool"))
							type = PropertyDef::EType::Bool;
						else if (!strcmp(typeString, "int"))
							type = PropertyDef::EType::Int;
						else if (!strcmp(typeString, "float"))
							type = PropertyDef::EType::Float;
						else if (!strcmp(typeString, "string"))
							type = PropertyDef::EType::String;
						else
							assert(false); // unrecognised type
					}
					else
						assert(false); // no type specifier

					//mDefs.push_back(PropertyDef(name, type));
					// match against the values in BasicDeviceFactory ctor for now
					if (!strcmp(name, "id"))
						mIDIndex = propertyIndex;
					else if (!strcmp(name, "name"))
						mNameIndex = propertyIndex;
					else if (!strcmp(name, "enabled"))
						mEnabledIndex = propertyIndex;
					else if (!strcmp(name, "value"))
						mValueIndex = propertyIndex;
					// else print 'ignoring NAME'

					token = strtok(nullptr, delimit);
					propertyIndex++;
				}
			}

			pclose(pipe);
		}
		else
			printf("failed to execute: %s\n", list.c_str());
	}
	else
		printf("section doesn't specify script\n");

	if (const char* alias = scriptConfig.GetValue("alias"))
		mAlias = alias;
	else
		printf("section doesn't specify an alias\n");
}

void ScriptSource::Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices)
{
	std::string list = mScript + " list"; // TODO: -list or list?
	if (FILE* pipe = popen(list.c_str(), "r"))
	{
		char buf[256];
		while (fgets(buf, sizeof(buf), pipe))
		{
			if (strlen(buf) <= 1)
				continue;
			buf[strlen(buf)-1] = 0; // remove \n

			if (buf[0] == '#')
				continue;
			
			const char delimit[] = ",";

			const char* id = nullptr;
			const char* name = nullptr;
			bool enabled = false;
			float value = 0;
			bool hasValue = true;

			char* token = strtok(buf, delimit);
			int propertyIndex = 0;
			while(token)
			{
				if (propertyIndex == mIDIndex)
					id = token;
				else if (propertyIndex == mNameIndex)
					name = token;
				else if (propertyIndex == mEnabledIndex)
					enabled = !strcmp(token, "True");
				else if (propertyIndex == mValueIndex)
					if (!strcmp(token, "None"))
						hasValue = false;
					else
						value = atof(token);

				token = strtok(nullptr, delimit);
				propertyIndex++;
			}

			assert(id);
			assert(name);

			Device* device = CreateDevice();
			device->mIniID = name; // following HueSource design, copy name here
			device->mSourceID = id;
			device->Property(Prop_Name).SetString(name);
			device->Property(Prop_Enabled).SetBool(enabled);
			device->Property(Prop_Value).SetFloat(value);
			device->Property(Prop_HasValue).SetBool(hasValue);

			devices.push_back(device);
		}

		pclose(pipe);
	}
}

bool ScriptSource::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData, float& outRequeueDelay)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();
	Device* scriptDevice = deviceMessage.mDevice;
	const char* deviceID = deviceMessage.mDevice->mSourceID.c_str();
	const int propID = deviceMessage.mChangedPropID;
	bool ok = true;
	
	const char* propName = deviceMessage.mDevice->mPropertyDefs[propID].GetName();
	char cmd[512];
	sprintf(cmd, "%s set %s %s ", mScript.c_str(), deviceID, propName);

	switch(propID)
	{
	case Prop_Enabled:
		strcat(cmd, scriptDevice->Property(propID).GetBool() ? "True" : "False");
		break;

	case Prop_Value:
		sprintf(cmd + strlen(cmd), "%.02f", scriptDevice->Property(propID).GetFloat());
		break;
	}

	system(cmd);

	return true;
}
