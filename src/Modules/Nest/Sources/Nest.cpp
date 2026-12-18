#include "Modules/Nest/Sources/Nest.h"
#include "Device/Message/DeviceMessage.h"
#include "Device/Message/DeviceMessageWorkerData.h"
#include "Util/Curl.h"
#include "Util/JsonBuf.h"
#include "Util/CRC32.h"

static const char* Server = "https://smartdevicemanagement.googleapis.com";

static const char* PathPrefix = "/v1/enterprises/";
// ProjectID goes in the middle
static const char* PathSuffix = "/devices";

static const char* ExpectedContentType = "application/json";

const float TempMin = 9.0f;
const float TempMax = 22.0f; // should be in the .ini
const float TempStep = 1.0f;

// delay sends to reduce the chance of being rate limited
const float NestSendDelay = 5.0f;
// when messages fail, requeue the message much later so we don't lose it
const float NestRetryDelay = 30.0f;

//#define DEBUG_NEST_NO_SET_TEMP

//
//
//

void NestDeviceUI::CopyDeviceStateToUIControls() const
{
	NestDevice* device = (NestDevice*)mDevice;

	BasicDeviceUI::CopyDeviceStateToUIControls();

	// read properties
	const float current = device->mCurrent.Get();
	const float target  = device->mValue.Get();

	// update ui
	UIToggleButton& uiButton = *mButton;
	UISlider& uiSlider = *mSlider;

	uiButton.mPressed.Set(mDevice->mValid ? (target > current) : false);
	UpdateText(uiButton, current);

	uiSlider.mMin.Set(TempMin);
	uiSlider.mMax.Set(TempMax);
	uiSlider.mStep.Set(TempStep);
}

void NestDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	NestDevice* device = (NestDevice*)mDevice;

	// note: doesn't call baseclass BasicDeviceUI::UIControlStateChangedUpdateDevice()

	const float current = device->mCurrent.Get();

	// read ui
	UIToggleButton& uiButton = *mButton;
	UISlider& uiSlider = *mSlider;
	bool enabled;
	float target;

	if (control == mButton)
	{
		{
			// read ui
			enabled = uiButton.mPressed.Get();
			target = enabled ? TempMax : TempMin;

			// update other ui elements
			uiSlider.mValue.Set(target);
			UpdateText(uiButton, current);

			// update other device property
			device->mValue.Set(target);

			// setup message (curio: we change the event type)
			message.mChangedProperty = &device->mValue;
		}
	}
	else if (control == mSlider)
	{
		{
			// read ui
			target = uiSlider.mValue.Get();
			enabled = (target > current);

			// update other ui elements
			uiButton.mPressed.Set(enabled);
			UpdateText(uiButton, current);

			// update other device property
			device->mEnabled.Set(enabled);

			// setup message
			message.mChangedProperty = &device->mValue;
		}
	}
	else assert(false);
}

void NestDeviceUI::UpdateText(UIButton& uiButton, float current) const
{
	if (mDevice->mValid)
	{
		char text[256];
		sprintf(text, " (%d)", (int)current);
		uiButton.mLabelSuffix.Set(text);
	}
}

//
//
//

NestSource::NestSource(const SecretsReader& secretsConfig)
	: Source("nest", secretsConfig)
{
	mClientID     = secretsConfig.GetValue(mName, "ClientID");
	mClientSecret = secretsConfig.GetValue(mName, "ClientSecret");
	mRefreshToken = secretsConfig.GetValue(mName, "RefreshToken");
	mProjectID    = secretsConfig.GetValue(mName, "ProjectID");

	if (mClientID.size() && mClientSecret.size() && mRefreshToken.size())
	{
		// yay
	}
	else
		printf("config section missing values\n"); // TODO: better
}

float NestSource::GetSendDelay() const 
{
	// introduce some basic throttling
	// - don't send the message until after this time.
	// - this increases the chance that when dragging the scroll bar we'll hit the ContentsCompatible()
	//   logic in MessageWorker and will update the old message, rather than sending a new one
	// remaining throttling will happen when Worker_SetTarget() curl code gives an error
	// and we return false, which will requeue our message until after a reasonable cooldown period
	return 1.0f;
}

bool NestSource::UI_GetSliderRanges(float& outMin, float& outMax, float& outStep) const
{
	outMin = TempMin;
	outMax = TempMax;
	outStep = TempStep;	

	return true;
}

PropertyData* NestSource::UI_GetLabelSuffixPropertyFor(Device& device) const
{
	NestDevice& nestDevice = (NestDevice&)device;
	return &nestDevice.mSuffix;
}

void NestSource::UI_ChangedDeviceProperty(Device& device, DeviceMessage& message) const
{
	NestDevice& nestDevice = (NestDevice&)device;

	if (message.mChangedProperty == &nestDevice.mEnabled)
	{
		float target = nestDevice.mEnabled.Get() ? TempMax : TempMin;

		nestDevice.mValue.Set(target);

		message.mChangedProperty = &nestDevice.mValue;
	}
	else if (message.mChangedProperty == &nestDevice.mValue)
	{
		UpdateDeviceEnabled(nestDevice);
	}
	else assert(false);
}

void NestSource::UpdateDeviceEnabled(NestDevice& nestDevice) const
{
	float target  = nestDevice.mValue.Get();
	float current = nestDevice.mCurrent.Get();

	nestDevice.mEnabled.Set(target > current); // TODO: possible to assign nestDevice.mEnabled directly, but then the callback isn't fired - this should probably be invalid

	if (nestDevice.mValid)
	{
		char text[256] = { 0 };
		sprintf(text, " (%d)", (int)current);
		nestDevice.mSuffix.Set(text);
	}
}

void NestSource::Worker_RefreshBearerToken(DeviceMessageWorkerData& workerData)
{
	char url[512];
	sprintf(url, "https://www.googleapis.com/oauth2/v4/token?client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token",
		mClientID.c_str(),
		mClientSecret.c_str(),
		mRefreshToken.c_str());

	std::string response = workerData.mCurl.Put(url, nullptr, "", false);
	//printf("response: %s\n", response.c_str());

	if (const json_t* json = workerData.mJsonBuf.create(response))
	{
		if (const char* access_token = json_getPropertyValue(json, "access_token"))
		{
			printf("NestSource: token=%s\n", access_token);
			mBearerToken = access_token;
		}
	}
}

void NestSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	if (mBearerToken.length() == 0)
	{
		printf("NestSource: refreshing bearer token\n");

		Worker_RefreshBearerToken(workerData);

		if (mBearerToken.length() == 0)
		{
			printf("NestSource::Populate() skipped, failed to get bearer token\n");
			return;
		}
	}

	Curl::Headers headers;
	headers.Add("Content-Type: application/json");
	char headerText[512];
	sprintf(headerText, "Authorization: Bearer %s", mBearerToken.c_str());
	headers.Add(headerText);

	char url[512];
	sprintf(url, "%s%s%s%s", Server, PathPrefix, mProjectID.c_str(), PathSuffix);

	std::string response = workerData.mCurl.Get(url, &headers, true);
	std::string unmangledResponse = response;
	//printf("NestSource: populate response %s\n", response.c_str());

	if (const json_t* json = workerData.mJsonBuf.create(response))
	{
		if (const json_t* error = json_getProperty(json, "error"))
		{
			const char* code = json_getPropertyValue(error, "code");

			printf("NestSource: error (%s)\n", unmangledResponse.c_str()); // json methods corrupt buffer
			if (!strcmp(code, "401"))
			{
				printf("NestSource: reset mBearerToken\n");
				mBearerToken.clear();
			}
		}
		else if (const json_t* deviceList = json_getChild(json))
		{
			if (deviceList->type == JSON_ARRAY)
			{
				for (const json_t* device = json_getChild(deviceList); device; device = json_getSibling(device))
				{
					const char* deviceID = nullptr;
					const char* humanName = nullptr;
					float currTempFloat = 0, targetTempFloat = 0;

					if (deviceID = json_getPropertyValue(device, "name"))
					{
						if (const json_t* deviceTraits = json_getProperty(device, "traits"))
						{
							if (const json_t* currTempProperty = json_getProperty(deviceTraits, "sdm.devices.traits.Temperature"))
								if (const json_t* ambient = json_getProperty(currTempProperty, "ambientTemperatureCelsius"))
									currTempFloat = (float)json_getReal(ambient);
							if (const json_t* targetTempProperty = json_getProperty(deviceTraits, "sdm.devices.traits.ThermostatTemperatureSetpoint"))
								if (const json_t* heat = json_getProperty(targetTempProperty, "heatCelsius"))
									targetTempFloat = (float)json_getReal(heat);
						}

						if (const json_t* parentRelations = json_getProperty(device, "parentRelations"))
							if (parentRelations->type == JSON_ARRAY)
								for (const json_t* relation = json_getChild(parentRelations); relation; relation = json_getSibling(relation))
									if (const char* parentName = json_getPropertyValue(relation, "displayName"))
										humanName = parentName;

						if (currTempFloat && targetTempFloat && humanName)
						{
							NestDevice* device = (NestDevice*)CreateDevice();

							//device->mIDInt = crc32_bitwise(deviceID, strlen(deviceID));
							device->mIniID = humanName;
							device->mSourceID = deviceID;
							device->mName.Set(humanName);

							device->mCurrent.Set(currTempFloat);
							device->mValue.Set(targetTempFloat);

							//v2: can't see a reason why this shouldn't be managed here >>
							device->mValid = true;
							device->mSuffix.Set("");
							UpdateDeviceEnabled(*device); 
							//v2: <<

							devices.push_back(device);
						}
					}
				}
			}
		}
	}
}

bool NestSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	NestDevice* nestDevice = (NestDevice*)deviceMessage.mDevice;
	const char* deviceID = deviceMessage.mDevice->mSourceID.c_str();
	bool ok = true;

	if (deviceMessage.mChangedProperty == &nestDevice->mEnabled)
	{
		assert(false);
	}
	else if (deviceMessage.mChangedProperty == &nestDevice->mValue)
	{
		float value = nestDevice->mValue.Get();
		printf("NestSource::QueueCallback() SetTarget %d %.02f\n", deviceID, value);
		ok = Worker_SetTarget(deviceWorkerData, deviceID, value);
	}

	if (!ok)
	{
		outRequeueDelay = NestRetryDelay;
		printf("NestSource: send returned an error, retry in %.02f seconds\n", NestRetryDelay);
	}

	return ok;
}

bool NestSource::Worker_SetTarget(DeviceMessageWorkerData& workerData, const char* deviceID, float target)
{
	#ifdef DEBUG_NEST_NO_SET_TEMP	
	//return false; // requeue
	return true; // pretend we sent it
	#else
	assert(mBearerToken.length());

	// TODO: tbh we could cache these, instead of storing the gBearerToken
	Curl::Headers headers;
	headers.Add("Content-Type: application/json");
	char headerText[512];
	sprintf(headerText, "Authorization: Bearer %s", mBearerToken.c_str());
	headers.Add(headerText);

	// https://developers.google.com/nest/device-access/traits/device/thermostat-temperature-setpoint
	char url[4096];
	sprintf(url, "%s/v1/%s:executeCommand", Server, deviceID);
	char json[4096];
	sprintf(json, 
		"{\n"
			"\"command\" : \"sdm.devices.commands.ThermostatTemperatureSetpoint.SetHeat\",\n"
			"\"params\" : {\n"
				"\"heatCelsius\" : %f\n"
			"}\n"
		"}",
		target);

	printf("NestSource: sending %s to %s\n", json, url);
	std::string response = workerData.mCurl.Put(url, &headers, json, false);
	printf("NestSource: response: %s\n", response.c_str());

	if (const json_t* json = workerData.mJsonBuf.create(response))
		if (const json_t* error = json_getProperty(json, "error"))
			return false;

	return true;
	#endif
}
