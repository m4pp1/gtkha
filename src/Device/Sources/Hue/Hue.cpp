// hue
// - api test: http://192.168.86.28/debug/clip.html
// - primer: https://tigoe.github.io/hue-control/
// - console: https://gist.github.com/wido/4e9ea46c628a1c84f049d77c27e37848

#include "Device/Sources/Hue/Hue.h"
#include "Device/DeviceMessage.h"
#include "Device/UIState.h"
#include "Util/ConfigFile.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"
#include "Worker.h"

const int MaxBrightness = 254; // from docs

//
//
//

void HueDevice::GetUIState(UIState& uiState) const
{
	BasicDevice::GetUIState(uiState);

	// read properties
	bool deviceEnabled = Property(EPropID::Enabled).GetBool();
	float value = Property(EPropID::Value).GetFloat();
	bool hasBrightness = mPropertyData[Prop_HasBrightness].GetBool();

	// update ui
    UIToggleButton& uiButton = GetUIEnabledButton(uiState);
    UISlider& uiSlider = GetUIValueSlider(uiState);

	uiButton.mPressed = deviceEnabled;
	uiSlider.mEnabled = deviceEnabled;
	uiSlider.mVisible = hasBrightness || !mValid;
	uiSlider.mValue = value;
}

// more specific implementation than Alsa, and has additional ui update
void HueDevice::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	switch((EPropID)propID)
	{
	case EPropID::Enabled:
		{
			// read ui
			bool pressed = GetUIEnabledButton(uiState).mPressed;

			// update other ui elements
			GetUIValueSlider(uiState).mEnabled = pressed;

			// update device property
			Property(EPropID::Enabled).SetBool(pressed);
		}
		break;

	case EPropID::Value:
		{
			// read ui
			float value = GetUIValueSlider(uiState).mValue;

			// update other ui elements

			// update device property
			Property(EPropID::Value).SetFloat(value);
		}
		break;
	}
}

//
//
//

HueSource::HueSource(const ConfigFile& config)
	: Source(config, "hue")
	, mDefs(BasicDevice::gDefs)
{
	mDefs.resize(HueDevice::Prop_Num);
	mDefs[HueDevice::Prop_Type]          = DevicePropertyDef("lightType",     DevicePropertyDef::EType::Enum);
	mDefs[HueDevice::Prop_HasBrightness] = DevicePropertyDef("hasBrightness", DevicePropertyDef::EType::Bool);

	mHeaders.Add("Content-Type: application/json");

	if (const ConfigFile::Section* section = config.GetSection(mSectionName))
	{
		if (const char* value = section->GetValue("server"))
			mHub = value;

		if (const char* value = section->GetValue("key"))
			mKey = value;
	}
}

void HueSource::Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices)
{
	assert(mHub.size() && mKey.size()); // TODO:

	Worker_PopulateGroups(workerData, devices);
	Worker_PopulateLights(workerData, devices);
}

void HueSource::Worker_PopulateGroups(WorkerData& workerData, std::vector<Device*>& devices)
{
	char url[512];
	sprintf(url, "https://%s/api/%s/groups", mHub.c_str(), mKey.c_str());
	std::string json = workerData.mCurl.Get(url, &mHeaders);

	if (const json_t* root = workerData.mJsonBuf.create(json))
	{
		for (const json_t* device = json_getChild(root); device; device = json_getSibling(device))
		{
			const char* lightId = json_getName(device);
			const char* lightName = json_getPropertyValue(device, "name");
			const char* lightType = json_getPropertyValue(device, "type");

			if (lightType && (!strcmp(lightType, "Room") || !strcmp(lightType, "LightGroup")))
			{
				const json_t* state = json_getProperty(device, "state");
				const char* anyOn = json_getPropertyValue(state, "any_on");
				const json_t* action = json_getProperty(device, "action");
				const char* bri = json_getPropertyValue(action, "bri");

				bool isLightOn = (!strcmp(anyOn, "true"));

				HueDevice* device = (HueDevice*)CreateDevice();
				//device->mIDInt = 256 + atoi(lightId);
				device->mIniID = lightName;
				device->mSourceID = lightId;
				device->mPrettyName = lightName;

				device->Property(BasicDevice::EPropID::Enabled).SetBool(isLightOn);
				device->mPropertyData[HueDevice::Prop_HasBrightness].SetBool(bri != nullptr);
				if (bri)
					device->Property(BasicDevice::EPropID::Value).SetFloat((float)atof(bri) / (float)MaxBrightness);
				else
					device->Property(BasicDevice::EPropID::Value).SetFloat(isLightOn ? 1.0f : 0.0f);

				device->mPropertyData[HueDevice::Prop_Type].SetEnum<HueDevice::EType>(!strcmp(lightType, "Room") ? HueDevice::EType::Room : HueDevice::EType::Group);

				devices.push_back(device);
			}
		}
	}
}

void HueSource::Worker_PopulateLights(WorkerData& workerData, std::vector<Device*>& devices)
{
	char url[512];
	sprintf(url, "https://%s/api/%s/lights", mHub.c_str(), mKey.c_str());
	std::string response = workerData.mCurl.Get(url, &mHeaders);

	if (const json_t* root = workerData.mJsonBuf.create(response))
	{
		for (const json_t* device = json_getChild(root); device; device = json_getSibling(device))
		{
			const char* lightId = json_getName(device);
			const char* lightName = json_getPropertyValue(device, "name");
			const char* lightType = json_getPropertyValue(device, "type");

			if (const json_t* state = json_getProperty(device, "state"))
			{
				const char* isOn = json_getPropertyValue(state, "on");
				const char* bri = json_getPropertyValue(state, "bri");

				bool isLightOn = (!strcmp(isOn, "true"));

				HueDevice* device = (HueDevice*)CreateDevice();
				//device->mIDInt = atoi(lightId);
				device->mIniID = lightName;
				device->mSourceID = lightId;
				device->mPrettyName = lightName;

				device->Property(BasicDevice::EPropID::Enabled).SetBool(isLightOn);
				device->mPropertyData[HueDevice::Prop_HasBrightness].SetBool(bri != nullptr);
				if (bri)
					device->Property(BasicDevice::EPropID::Value).SetFloat((float)atof(bri) / (float)MaxBrightness);
				else
					device->Property(BasicDevice::EPropID::Value).SetFloat(isLightOn ? 1.0f : 0.0f);

				device->mPropertyData[HueDevice::Prop_Type].SetEnum<HueDevice::EType>(HueDevice::EType::Light);

				#if 0 // send test message
				DeviceMessage* dummy = new DeviceMessage;
				dummy->mDevice = device;
				JsonBuf json;
				Curl curl;
				WorkerData workerData(json, curl);
				device->mHandler->Worker_HandleMessage(std::shared_ptr<Message>(dummy), workerData);
				#endif

				devices.push_back(device);
			}
		}
	}
}

// we could have the queue callback pass in a 'bool debug' to make the printf()s conditional
bool HueSource::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) // TODO: surely const message
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();
	HueDevice* hueDevice = (HueDevice*)deviceMessage.mDevice;
	int deviceID = atoi(hueDevice->mSourceID.c_str());
	const BasicDevice::EPropID propID = (BasicDevice::EPropID)deviceMessage.mChangedPropID;
	HueDevice::EType type = hueDevice->mPropertyData[HueDevice::Prop_Type].GetEnum<HueDevice::EType>(); 

	switch(propID)
	{
	case BasicDevice::EPropID::Enabled:
		{
			bool enabled = hueDevice->Property(propID).GetBool();

			switch(type)
			{
			case HueDevice::EType::Group:
				printf("Msg: HueSource::QueueCallback() SetGroupEnabled %d %d\n", deviceID, enabled);
				Worker_SetGroupEnabled(workerData, deviceID, enabled);
				break;
			case HueDevice::EType::Light:
				printf("Msg: HueSource::QueueCallback() SetLightEnabled %d %d\n", deviceID, enabled);
				Worker_SetLightEnabled(workerData, deviceID, enabled);
				break;
			}
		}
		break;

	case BasicDevice::EPropID::Value:
		{
			float value = hueDevice->Property(propID).GetFloat();

			switch(type)
			{
			case HueDevice::EType::Light:
				printf("Msg: HueSource::QueueCallback() SetLightValue %d %.02f\n", deviceID, value);
				Worker_SetLightValue(workerData, deviceID, value);
				break;		
			}
		}
		break;
	}

	return true;
}

void HueSource::Worker_SetGroupEnabled(WorkerData& workerData, int groupID, bool enabled)
{
	char url[512];
	sprintf(url, "https://%s/api/%s/groups/%d/action", mHub.c_str(), mKey.c_str(), groupID);

	char json[512];
	sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

	workerData.mCurl.Put(url, &mHeaders, json);
}

void HueSource::Worker_SetLightEnabled(WorkerData& workerData, int lightID, bool enabled)
{
	char url[512];
	sprintf(url, "https://%s/api/%s/lights/%d/state", mHub.c_str(), mKey.c_str(), lightID);

	char json[512];
	sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

	workerData.mCurl.Put(url, &mHeaders, json);
}

void HueSource::Worker_SetLightValue(WorkerData& workerData, int lightID, float brightness)
{
	char url[512];
	sprintf(url, "https://%s/api/%s/lights/%d/state", mHub.c_str(), mKey.c_str(), lightID);

	char json[512];
	sprintf(json,"{\"bri\": %d}", (int)(brightness * MaxBrightness));

	workerData.mCurl.Put(url, &mHeaders, json);
}
