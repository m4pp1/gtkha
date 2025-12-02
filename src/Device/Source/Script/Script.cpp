#include "Device/Source/Script/Script.h"
#include "Device/Message/DeviceMessage.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Curl.h"
#include "Util/JsonBuf.h"
#include "Util/CRC32.h"

//
//
//

class ProcessScriptReader : public ScriptReader
{
public:
	ProcessScriptReader(const char* cmd)
	{
		mFile = popen(cmd, "r");
	}

	~ProcessScriptReader()
	{
		pclose(mFile);
	}

	virtual bool ReadLine(std::string& output) override
	{
		if (mFile)
		{
			char buf[256];
			if (fgets(buf, sizeof(buf), mFile) && strlen(buf) > 1)
			{
				buf[strlen(buf)-1] = 0; // remove \n

				output = buf;
				return true;
			}
		}

		return false;
	}

private:
	FILE* mFile;
};

//
//
//

void ScriptDeviceUI::CopyDeviceStateToUIControls() const
{
	ScriptDevice* device = (ScriptDevice*)mDevice;

	BasicDeviceUI::CopyDeviceStateToUIControls();

	// read properties
	const bool hasValue = device->mHasValue.Get();

	// update ui
	if (mDevice->mValid)
		mSlider->mVisible &= hasValue;
}

void ScriptDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	BasicDeviceUI::UIControlStateChangedUpdateDevice(control, message);
}

//
//
//

ScriptSource::ScriptSource(const SecretsReader& secretsConfig)
	: Source("script", secretsConfig) // TODO: tbh we could probably set this correctly, rather than overriding GetName()
{
}

ScriptReader* ScriptSource::CreateScriptReader(const char* cmd)
{
	return new ProcessScriptReader(cmd);
}

void ScriptSource::Load(const ConfigFileSection& scriptConfig)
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
			Reflectable::TypeInfo templateReflectData;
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
		
		if (const char* suffix = scriptConfig.GetValue("suffix"))
			mSuffix = std::string(" ") + suffix;

		std::string list = mScript + " list" + mSuffix; // -list or list?
		if (ScriptReader* reader = CreateScriptReader(list.c_str()))
		{
			std::string line;
			if (reader->ReadLine(line))
			{
				const char delimit[] = ",";
				char* buf = const_cast<char*>(line.c_str());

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

			delete reader;

			// check ScriptMandatory properties were satisfied
			bool ok = true;
			for(int deviceIndex = 0; deviceIndex < mDeviceToScriptIndex.size(); ++deviceIndex)
			{
				const PropertyDef& def = mDeviceReflectData.mDefs[deviceIndex];

				if (mDeviceToScriptIndex[deviceIndex] == -1 &&
					def.mFlags & PropertyDef::Flag_ScriptMandatory)
				{
					printf("%s: script did not provide data\n", def.mName);
					ok = false;
				}
			}
			if (mIDScriptIndex == -1)
			{
				printf("id: script did not provide data\n");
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
	const int scriptDebug = 0;

	std::string list = mScript + " list" + mSuffix; // TODO: -list or list?
	if (scriptDebug) printf("running %s\n", list.c_str());

	if (ScriptReader* reader = CreateScriptReader(list.c_str()))
	{
		int numMandatoryValues = 1; // index is mandatory
		for(const PropertyDef& def : mDeviceReflectData.mDefs)
			if (def.mFlags & PropertyDef::Flag_ScriptMandatory)
				numMandatoryValues++;

		std::string line;
		while (reader->ReadLine(line))
		{
			char* buf = const_cast<char*>(line.c_str());

			if (scriptDebug) printf("- got %s\n", buf);

			if (buf[0] == '#')
				continue;
			
			std::string originalString(buf);
			const char delimit[] = ",";

			const char* id = nullptr;
			const char* name = nullptr;
			bool enabled = false;
			float value = 0;
			bool hasValue = true;
			int mandatoryValuesFound = 0;

			Device* device = CreateDevice();
			int scriptIndex = 0;
			char* state;
			for(char* token = strtok_r(buf, delimit, &state); token; token = strtok_r(nullptr, delimit, &state), scriptIndex++)
			{
				if (scriptIndex == mIDScriptIndex)
				{
					device->mSourceID = token;
					mandatoryValuesFound++;
				}
				else
				{
					const int deviceIndex = mScriptToDeviceIndex[scriptIndex];
					const PropertyDef& def = mDeviceReflectData.mDefs[deviceIndex];

					switch(def.mType)
					{
					case PropertyType::Bool:
						if (BoolPropertyData* out = device->GetPropDataFor<BoolPropertyData>(def))
						{
							bool value = !strcmp(token, "True");
							out->Set(value);
						}
						break;
					case PropertyType::Int:
						if (IntPropertyData* out = device->GetPropDataFor<IntPropertyData>(def))
						{
							int value = atoi(token);
							out->Set(value);
						}
						break;
					case PropertyType::Float:
						if (FloatPropertyData* out = device->GetPropDataFor<FloatPropertyData>(def))
						{
							bool noneValue = !strcmp(token, "None");
							bool hasValue = !noneValue;
							float value = hasValue ? atof(token) : 0.0f;
							out->Set(value);
						}
						break;
					case PropertyType::FixedString:
						if (FixedStringPropertyData* out = device->GetPropDataFor<FixedStringPropertyData>(def))
						{
							char* value = token;
							out->Set(value);
						}
						break;
					}

					mandatoryValuesFound++;
				}
			}

			if (mandatoryValuesFound >= numMandatoryValues)
			{
				device->mIniID = device->mName.Get();

				devices.push_back(device);
			}
			else
			{
				#if 0 // some input is now coming from client responses where the server has throw()n, log while resolving this
				printf("insufficient data: %s\n", originalString.c_str());
				#else
				assert(false); // not all fields from header were provided
				#endif

				delete device;
			}
		}

		delete reader;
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
