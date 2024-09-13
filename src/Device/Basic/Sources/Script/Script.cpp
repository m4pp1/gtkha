#include "Device/Basic/Sources/Script/Script.h"
#include "Device/DeviceMessage.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Curl.h"
#include "Util/JsonBuf.h"
#include "Util/CRC32.h"

//
//
//

void ScriptDeviceUI::GetUIState(UIState& uiState) const
{
	ScriptDevice* device = (ScriptDevice*)mDevice;

	BasicDeviceUI::GetUIState(uiState);

	// read properties
	const bool hasValue = device->mHasValue.Get();

	// update ui
	if (mDevice->mValid)
		mSlider->mVisible &= hasValue;
}

void ScriptDeviceUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
{
	BasicDeviceUI::UIStateChanged(control, uiState, message);
}

//
//
//

ScriptSource::ScriptSource(const SecretsReader& secretsConfig, const ConfigFileSection& scriptConfig)
	: Source("script", secretsConfig) // TODO: tbh we could probably set this correctly, rather than overriding GetName()
{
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
					PropertyType type = PropertyType::Invalid;
					char* name = token;
					char* typeString = strchr(name, ':');
					if (typeString)
					{
						*typeString++ = 0;

						if (!strcmp(typeString, "bool"))
							type = PropertyType::Bool;
						else if (!strcmp(typeString, "int"))
							type = PropertyType::Int;
						else if (!strcmp(typeString, "float"))
							type = PropertyType::Float;
						else if (!strcmp(typeString, "string"))
							type = PropertyType::FixedString;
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

void ScriptSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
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

			ScriptDevice* device = (ScriptDevice*)CreateDevice();
			device->mIniID = name; // following HueSource design, copy name here
			device->mSourceID = id;
			device->mName.Set(name);
			device->mEnabled.Set(enabled);
			device->mValue.Set(value);
			device->mHasValue.Set(hasValue);

			devices.push_back(device);
		}

		pclose(pipe);
	}
}

bool ScriptSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	ScriptDevice* scriptDevice = (ScriptDevice*)deviceMessage.mDevice;
	const char* deviceID = deviceMessage.mDevice->mSourceID.c_str();
	bool ok = true;
	
	const PropertyDef* propDef = scriptDevice->GetPropDefFor(deviceMessage.mChangedProperty);
	const char* propName = propDef->mName;
	char cmd[512];
	sprintf(cmd, "%s set %s %s ", mScript.c_str(), deviceID, propName);

	if (deviceMessage.mChangedProperty == &scriptDevice->mEnabled)
		strcat(cmd, scriptDevice->mEnabled.Get() ? "True" : "False");
	else if (deviceMessage.mChangedProperty == &scriptDevice->mValue)
		sprintf(cmd + strlen(cmd), "%.02f", scriptDevice->mValue.Get());

	int ret = system(cmd);
	ok = (ret == 0);

	return true;
}
