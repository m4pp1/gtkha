// hue
// - api test: http://192.168.86.28/debug/clip.html
// - primer: https://tigoe.github.io/hue-control/
// - console: https://gist.github.com/wido/4e9ea46c628a1c84f049d77c27e37848

#include "Modules/Hue/Sources/Hue.h"
#include "Device/DeviceMessage.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"

const int MaxBrightness = 254; // from docs

//
//
//

void HueDeviceUI::GetUIState(UIState& uiState) const
{
	HueDevice* device = (HueDevice*)mDevice;

	BasicDeviceUI::GetUIState(uiState);

	UpdateSliderEnabled(uiState);

	// devices without brightness (eg. switches), shouldn't have a brightness slider
	if (device->mHasBrightness.mValue == false)
		GetUIValueSlider(uiState).mVisible = false;
}

void HueDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
	BasicDeviceUI::UIStateChanged(controlID, uiState, message);

	UpdateSliderEnabled(uiState);
}

void HueDeviceUI::UpdateSliderEnabled(UIState& uiState) const
{
	GetUIValueSlider(uiState).mEnabled = GetUIEnabledButton(uiState).mPressed.mValue;
}

//
//
//

HueSource::HueSource(const SecretsReader& secretsConfig)
	: Source("hue", secretsConfig)
{
	mHeaders.Add("Content-Type: application/json");

	if (const char* value = secretsConfig.GetValue(mName, "server"))
		mHub = value;

	if (const char* value = secretsConfig.GetValue(mName, "key"))
		mKey = value;
}

void HueSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	assert(mHub.size() && mKey.size()); // TODO:

	Worker_PopulateGroups(workerData, devices);
	Worker_PopulateLights(workerData, devices);
}

void HueSource::Worker_PopulateGroups(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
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
				device->mName.Set(lightName);

				device->mEnabled.Set(isLightOn);
				device->mHasBrightness.Set(bri != nullptr);
				if (bri)
					device->mValue.Set((float)atof(bri) / (float)MaxBrightness);
				else
					device->mValue.Set(isLightOn ? 1.0f : 0.0f);

				//device->Property(Prop_Type).SetEnum<EType>(!strcmp(lightType, "Room") ? EType::Room : EType::Group);
				device->mType.Set( (!strcmp(lightType, "Room") ? (int)HueDevice::EType::Room : (int)HueDevice::EType::Group) ); // TODO: would be good if we could get enums back

				devices.push_back(device);
			}
		}
	}
}

void HueSource::Worker_PopulateLights(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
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

				// TODO: this should be sharing way more code, eg. just through a ctor
				HueDevice* device = (HueDevice*)CreateDevice();
				//device->mIDInt = 256 + atoi(lightId);
				device->mIniID = lightName;
				device->mSourceID = lightId;
				device->mName.Set(lightName);

				device->mEnabled.Set(isLightOn);
				device->mHasBrightness.Set(bri != nullptr);
				if (bri)
					device->mValue.Set((float)atof(bri) / (float)MaxBrightness);
				else
					device->mValue.Set(isLightOn ? 1.0f : 0.0f);

				//device->Property(Prop_Type).SetEnum<EType>(EType::Light);
				device->mType.Set( (int)HueDevice::EType::Light ); // TODO: would be good if we could get enums back

				#if 0 // send test message. ironically, untested
				DeviceMessage* dummy = new DeviceMessage;
				dummy->mDevice = device;
				JsonBuf json;
				Curl curl;
				WorkerData workerData(json, curl);
				float requeueDelay;
				device->mHandler->Worker_HandleMessage(std::shared_ptr<Message>(dummy), workerData, requeueDelay);
				#endif

				devices.push_back(device);
			}
		}
	}
}

// we could have the queue callback pass in a 'bool debug' to make the printf()s conditional
bool HueSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) // TODO: surely const message
{
	HueDevice* hueDevice = (HueDevice*)deviceMessage.mDevice;
	int deviceID = atoi(hueDevice->mSourceID.c_str());
	HueDevice::EType type = (HueDevice::EType)hueDevice->mType.mValue;//->Property(Prop_Type).GetEnum<EType>(); 

	if (deviceMessage.mChangedProperty == &hueDevice->mEnabled)
	{
		{
			bool enabled = hueDevice->mEnabled.mValue;

			switch(type)
			{
			case HueDevice::EType::Group:
				printf("Msg: HueSource::QueueCallback() SetGroupEnabled %d %d\n", deviceID, enabled);
				Worker_SetGroupEnabled(deviceWorkerData, deviceID, enabled);
				break;
			case HueDevice::EType::Light:
				printf("Msg: HueSource::QueueCallback() SetLightEnabled %d %d\n", deviceID, enabled);
				Worker_SetLightEnabled(deviceWorkerData, deviceID, enabled);
				break;
			}
		}
	}
	else if (deviceMessage.mChangedProperty == &hueDevice->mValue)
	{
		{
			float value = hueDevice->mValue.mValue;

			switch(type)
			{
			case HueDevice::EType::Light:
				printf("Msg: HueSource::QueueCallback() SetLightValue %d %.02f\n", deviceID, value);
				Worker_SetLightValue(deviceWorkerData, deviceID, value);
				break;		
			}
		}
	}

	return true;
}

void HueSource::Worker_SetGroupEnabled(DeviceMessageWorkerData& workerData, int groupID, bool enabled)
{
	char url[512];
	sprintf(url, "https://%s/api/%s/groups/%d/action", mHub.c_str(), mKey.c_str(), groupID);

	char json[512];
	sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

	workerData.mCurl.Put(url, &mHeaders, json);
}

void HueSource::Worker_SetLightEnabled(DeviceMessageWorkerData& workerData, int lightID, bool enabled)
{
	char url[512];
	sprintf(url, "https://%s/api/%s/lights/%d/state", mHub.c_str(), mKey.c_str(), lightID);

	char json[512];
	sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

	workerData.mCurl.Put(url, &mHeaders, json);
}

void HueSource::Worker_SetLightValue(DeviceMessageWorkerData& workerData, int lightID, float brightness)
{
	char url[512];
	sprintf(url, "https://%s/api/%s/lights/%d/state", mHub.c_str(), mKey.c_str(), lightID);

	char json[512];
	sprintf(json,"{\"bri\": %d}", (int)(brightness * MaxBrightness));

	workerData.mCurl.Put(url, &mHeaders, json);
}
