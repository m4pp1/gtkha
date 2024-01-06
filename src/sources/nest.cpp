#include "sources/nest.h"
#include "util/curl.h"
#include "util/ConfigFile.h"
#include "util/jsonbuf.h"
#include "util/crc32.h"
#include "worker.h"

static const char* Server = "https://smartdevicemanagement.googleapis.com";
static const char* Path = "/v1/enterprises/67297ad4-7913-43ed-aaa2-04a1252abf24/devices"; // TODO:
static const char* ExpectedContentType = "application/json";

const float TempMin = 9.0f;
const float TempMax = 22.0f; // should be in the .ini
const float TempStep = 1.0f;

// delay sends to reduce the chance of being rate limited
const float NestSendDelay = 5.0f;
// when messages fail, requeue the message much later so we don't lose it
const float NestRetryDelay = 30.0f;

//
//
//

void NestDevice::GetState(UIState& uiState) const
{
	//printf("NestDevice::GetState()\n");
  Device::GetState(uiState);
	
	char text[256];
	sprintf(text, "%s (%d)", uiState.mText.c_str(), (int)mCurrent);
	uiState.mText = text;

	uiState.mEnableButtonPressed = mValue > mCurrent;
	uiState.mValueButtonEnabled = true;
	uiState.mValue = mValue;

	uiState.mMin = TempMin;
	uiState.mMax = TempMax;
	uiState.mStep = TempStep;
}

void NestDevice::EnabledClicked(UIState& uiState)
{
	NestSource* nestSource = (NestSource*)mSource;
  bool enabled = uiState.mEnableButtonPressed;

	float target = enabled ? TempMax : TempMin;
	#if 0
	nestSource->SetTarget(mIDStr.c_str(), target);
	#else
  SourceMessage* event = new SourceMessage;
  event->mSource = mSource;
  event->mDevice = this;
  event->mEventType = (int)NestSource::EventType::SetTarget;
  event->mEventParam.f = target;
  Worker::QueueMessage(event, NestSendDelay);
	#endif

	mEnabled = enabled;
	uiState.mValue = target;
}

void NestDevice::ValueChanged(UIState& uiState)
{
	//printf("NestDevice::ValueChanged()\n");

	NestSource* nestSource = (NestSource*)mSource;
  float value = uiState.mValue;

	#if 0
	nestSource->SetTarget(mIDStr.c_str(), value);
	#else // duped code
  SourceMessage* event = new SourceMessage;
  event->mSource = mSource;
  event->mDevice = this;
  event->mEventType = (int)NestSource::EventType::SetTarget;
  event->mEventParam.f = value;
  Worker::QueueMessage(event, NestSendDelay);
	#endif

	mValue = value;
	uiState.mEnableButtonPressed = mValue > mCurrent;
}

void NestDevice::UpdateStateFrom(const Device& srcDevice)
{
	//printf("NestDevice::UpdateStateFrom()\n");

	Device::UpdateStateFrom(srcDevice);

	const NestDevice& srcNestDevice = (const NestDevice&)srcDevice;
	mCurrent = srcNestDevice.mCurrent;
}

//
//
//

NestSource::NestSource(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf)
	: Source(config, curl, jsonBuf, "nest")
{
	if (const ConfigFile::Section* section = config.GetSection(mSectionName))
	{
		mClientID = section->GetValue("ClientID");
		mClientSecret = section->GetValue("ClientSecret");
		mRefreshToken = section->GetValue("RefreshToken");

		if (mClientID.size() && mClientSecret.size() && mRefreshToken.size())
		{
			// yay
		}
		else
			printf("config section missing values\n"); // TODO: better
	}
	else
		printf("failed to read [nest] from config\n");
}

void NestSource::RefreshBearerToken(JsonBuf& jsonBuf)
{
	char url[512];
  sprintf(url, "https://www.googleapis.com/oauth2/v4/token?client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token",
      mClientID.c_str(),
      mClientSecret.c_str(),
      mRefreshToken.c_str());

  std::string response = mCurl.Put(url, nullptr, "", false);
  //printf("response: %s\n", response.c_str());

	if (const json_t* json = jsonBuf.create(response))
	{
    if (const char* access_token = json_getPropertyValue(json, "access_token"))
    {
  		printf("NestSource: token=%s\n", access_token);
  		mBearerToken = access_token;
    }
	}
}

void NestSource::Populate(JsonBuf& jsonBuf, std::vector<Device*>& devices)
{
	if (mBearerToken.length() == 0)
	{
		printf("NestSource: refreshing bearer token\n");

		RefreshBearerToken(jsonBuf);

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
	sprintf(url, "%s/%s", Server, Path);

	std::string response = mCurl.Get(url, &headers, true);
  //printf("NestSource: populate response %s\n", response.c_str());

	if (const json_t* json = jsonBuf.create(response))
  {
    if (const json_t* error = json_getProperty(json, "error"))
    {
      const char* code = json_getPropertyValue(error, "code");

    	printf("NestSource: error (%s)\n", code);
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
          		NestDevice* device = new NestDevice;

        			//device->mIDInt = crc32_bitwise(deviceID, strlen(deviceID));
          		device->mIniID = humanName;
          		device->mSourceID = deviceID;
          		device->mPrettyName = humanName;
          		device->mSource = this;

          		device->mCurrent = currTempFloat;
          		device->mValue = targetTempFloat;

        			devices.push_back(device);
            }
          }
        }
      }
    }
  }
}

bool NestSource::QueueCallback(SourceMessage& message, WorkerData& workerData)
{
  const char* deviceID = message.mDevice->mSourceID.c_str();
  bool ok = true;

  switch((EventType)message.mEventType)
  {
	case EventType::SetTarget:
    printf("NestSource::QueueCallback() SetTarget %d %.02f\n", deviceID, message.mEventParam.f);
    ok = SetTarget(workerData, deviceID, message.mEventParam.f);
  }

  if (!ok)
  {
  	printf("NestSource: send returned an error, retry in %.02f seconds\n", NestRetryDelay);
  	SourceMessage* newMessage = new SourceMessage(message);
	  Worker::QueueMessage(newMessage, NestRetryDelay);
  }

  return true; // TODO: fix me
}

bool NestSource::SetTarget(WorkerData& workerData, const char* deviceID, float target)
{
//return false;	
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
}
