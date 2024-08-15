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
	BasicDeviceUI::GetUIState(uiState);

	UpdateSliderEnabled(uiState);

	// devices without brightness (eg. switches), shouldn't have a brightness slider
	if (Property(HueSource::Prop_HasBrightness).GetBool() == false)
		GetUIValueSlider(uiState).mVisible = false;
}

void HueDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
	BasicDeviceUI::UIStateChanged(controlID, uiState, message);

	UpdateSliderEnabled(uiState);
}

void HueDeviceUI::UpdateSliderEnabled(UIState& uiState) const
{
	GetUIValueSlider(uiState).mEnabled = GetUIEnabledButton(uiState).mPressed.GetBool();
}

//
//
//

HueSource::HueSource(const SecretsReader& secretsConfig)
	: Source("hue", secretsConfig)
{
	mDefs.resize(Prop_Num);
	mDefs[Prop_Type]          = PropertyDef("lightType",     EType::Num);
	mDefs[Prop_HasBrightness] = PropertyDef("hasBrightness", /*false*/true); // TODO: HACKed this to true, because nothing is monitoring the binding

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

				Device* device = CreateDevice();
				//device->mIDInt = 256 + atoi(lightId);
				device->mIniID = lightName;
				device->mSourceID = lightId;
				device->Property(Prop_Name).SetString(lightName);

				device->Property(Prop_Enabled).SetBool(isLightOn);
				device->Property(Prop_HasBrightness).SetBool(bri != nullptr);
				if (bri)
					device->Property(Prop_Value).SetFloat((float)atof(bri) / (float)MaxBrightness);
				else
					device->Property(Prop_Value).SetFloat(isLightOn ? 1.0f : 0.0f);

				device->Property(Prop_Type).SetEnum<EType>(!strcmp(lightType, "Room") ? EType::Room : EType::Group);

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

				Device* device = CreateDevice();
				//device->mIDInt = atoi(lightId);
				device->mIniID = lightName;
				device->mSourceID = lightId;
				device->Property(Prop_Name).SetString(lightName);

				device->Property(Prop_Enabled).SetBool(isLightOn);
				device->Property(Prop_HasBrightness).SetBool(bri != nullptr);
				if (bri)
					device->Property(Prop_Value).SetFloat((float)atof(bri) / (float)MaxBrightness);
				else
					device->Property(Prop_Value).SetFloat(isLightOn ? 1.0f : 0.0f);

				device->Property(Prop_Type).SetEnum<EType>(EType::Light);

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
bool HueSource::Worker_HandleMessage(std::shared_ptr<Message> message, MessageWorkerData* workerData, float& outRequeueDelay) // TODO: surely const message
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();
	Device* hueDevice = deviceMessage.mDevice;
	int deviceID = atoi(hueDevice->mSourceID.c_str());
	const int propID = deviceMessage.mChangedPropID;
	EType type = hueDevice->Property(Prop_Type).GetEnum<EType>(); 

	DeviceMessageWorkerData* deviceWorkerData = static_cast<DeviceMessageWorkerData*>(workerData);
	switch(propID)
	{
	case Prop_Enabled:
		{
			bool enabled = hueDevice->Property(propID).GetBool();

			switch(type)
			{
			case EType::Group:
				printf("Msg: HueSource::QueueCallback() SetGroupEnabled %d %d\n", deviceID, enabled);
				Worker_SetGroupEnabled(*deviceWorkerData, deviceID, enabled);
				break;
			case EType::Light:
				printf("Msg: HueSource::QueueCallback() SetLightEnabled %d %d\n", deviceID, enabled);
				Worker_SetLightEnabled(*deviceWorkerData, deviceID, enabled);
				break;
			}
		}
		break;

	case Prop_Value:
		{
			float value = hueDevice->Property(propID).GetFloat();

			switch(type)
			{
			case EType::Light:
				printf("Msg: HueSource::QueueCallback() SetLightValue %d %.02f\n", deviceID, value);
				Worker_SetLightValue(*deviceWorkerData, deviceID, value);
				break;		
			}
		}
		break;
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
