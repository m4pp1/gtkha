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

		// reflect a template device to gather Properties relevent to Script
		mDeviceReflectData.mDefs.clear();
		{
			Device* templateDevice = CreateDevice();
			Reflectable::Data templateReflectData;
			templateDevice->Reflect(templateReflectData);

			for(const PropertyDef& def : templateReflectData.mDefs)
				if (def.mFlags & PropertyDef::Flag_Script)
					mDeviceReflectData.mDefs.push_back(def);

			delete templateDevice;
		}
		mDeviceToScriptIndex.clear();
		mDeviceToScriptIndex.resize(mDeviceReflectData.mDefs.size(), def_not_found);
		mScriptToDeviceIndex.clear();
		mScriptToDeviceIndex.resize(mDeviceReflectData.mDefs.size(), def_not_found);
		mIDScriptIndex = def_not_found;

		// TODO: 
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
				int scriptIndex = 0;
				for(char* token = strtok(&buf[1], delimit); token; token = strtok(nullptr, delimit), scriptIndex++)
				{
					// read name and type pair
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

					// match name against defs
					int deviceIndex = -1;
					for(int deviceIndexSearch = 0; deviceIndexSearch < (int)mDeviceReflectData.mDefs.size(); ++deviceIndexSearch)
					{
						const PropertyDef& def = mDeviceReflectData.mDefs[deviceIndexSearch];
						if (!strcmp(def.mName, name))
							deviceIndex = deviceIndexSearch;
						else if (!strcmp(def.mName, "label") && !strcmp(name, "name"))
							deviceIndex = deviceIndexSearch; // fudge for script using 'name', it's property is still called 'label'
					}

					if (deviceIndex != -1)
					{
						mScriptToDeviceIndex[scriptIndex] = deviceIndex;
						mDeviceToScriptIndex[deviceIndex] = scriptIndex;
					}
					else if (!strcmp(name, "id"))
					 	mIDScriptIndex = scriptIndex;
					else
						assertm("%s: script produced unrecognised data", name);
				}
			}

			pclose(pipe);

			// check ScriptMandatory properties were satisfied
			bool ok = true;
			for(int deviceIndex = 0; deviceIndex < mDeviceToScriptIndex.size(); ++deviceIndex)
			{
				const PropertyDef& def = mDeviceReflectData.mDefs[deviceIndex];

				if (mDeviceToScriptIndex[deviceIndex] == -1 &&
					def.mFlags & PropertyDef::Flag_ScriptMandatory)
				{
					printf("%s: script did not provide data", def.mName);
					ok = false;
				}
			}
			if (mIDScriptIndex == -1)
			{
				printf("id: script did not provide data");
				ok = false;
			}

			if (!ok)
				exit(1);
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

			ScriptDevice* device = (ScriptDevice*)CreateDevice();
			int scriptIndex = 0;
			for(char* token = strtok(buf, delimit); token; token = strtok(nullptr, delimit), scriptIndex++)
			{
				if (scriptIndex == mIDScriptIndex)
				{
					device->mSourceID = token;
				}
				else
				{
					const int deviceIndex = mScriptToDeviceIndex[scriptIndex];
					const PropertyDef& def = mDeviceReflectData.mDefs[deviceIndex];

					switch(def.mType)
					{
					case PropertyType::Bool:
						{
							// TODO: Need to find somewhere more generic to do this. Reader::CreateDeviceFromHNode() does something similar #ptrmaths
							BoolPropertyData* out = (BoolPropertyData*)((char*)device + def.mOffset);
							bool value = !strcmp(token, "True");
							out->Set(value);
						}
						break;
					case PropertyType::Int:
						{
							IntPropertyData* out = (IntPropertyData*)((char*)device + def.mOffset);
							int value = atoi(token);
							out->Set(value);
						}
						break;
					case PropertyType::Float:
						{
							FloatPropertyData* out = (FloatPropertyData*)((char*)device + def.mOffset);
							bool noneValue = !strcmp(token, "None");
							bool hasValue = !noneValue;
							float value = hasValue ? atof(token) : 0.0f;
							out->Set(value);
						}
						break;
					case PropertyType::FixedString:
						{
							FixedStringPropertyData* out = (FixedStringPropertyData*)((char*)device + def.mOffset);
							char* value = token;
							out->Set(value);
						}
						break;
					}
				}
			}

			if (scriptIndex == mScriptToDeviceIndex.size())
			{
				device->mIniID = device->mName.Get();

				devices.push_back(device);
			}
			else
			{
				assert(false); // not all fields from header were provided
				delete device;
			}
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
