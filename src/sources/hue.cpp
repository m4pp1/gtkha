// hue
// - api test: http://192.168.86.28/debug/clip.html
// - primer: https://tigoe.github.io/hue-control/
// - console: https://gist.github.com/wido/4e9ea46c628a1c84f049d77c27e37848

#include "sources/hue.h"
#include "util/ConfigFile.h"
#include "util/jsonbuf.h"
#include "util/curl.h"
#include "worker.h"

const int MaxBrightness = 254; // from docs

//
//
//

void HueDevice::GetState(UIState& uiState) const
{
  Device::GetState(uiState);
  uiState.mEnableButtonPressed = mEnabled;
  uiState.mValueButtonEnabled = mEnabled;
  uiState.mValue = mValue;
}

void HueDevice::EnabledClicked(UIState& uiState)
{
  HueSource* hueSource = (HueSource*)mSource;
  bool enabled = uiState.mEnableButtonPressed;

  SourceMessage* event = new SourceMessage;
  event->mSource = mSource;
  event->mDevice = this;

  switch(mType)
  {
  case HueDevice::Type::Group:
    #if 0
    hueSource->SetGroupEnabled(mIDInt, enabled);
    #else
    event->mEventType = (int)HueSource::EventType::SetGroupEnabled;
    event->mEventParam.b = enabled;
    Worker::QueueMessage(event);
    #endif
    break;
  case HueDevice::Type::Light:
    #if 0
    hueSource->SetLightEnabled(mIDInt, enabled);
    #else
    event->mEventType = (int)HueSource::EventType::SetLightEnabled;
    event->mEventParam.b = enabled;
    Worker::QueueMessage(event);
    #endif
    break;
  }

  mEnabled = enabled;
  uiState.mValueButtonEnabled = uiState.mEnableButtonPressed;
}

void HueDevice::ValueChanged(UIState& uiState)
{
  HueSource* hueSource = (HueSource*)mSource;
  float value = uiState.mValue;

  SourceMessage* event = new SourceMessage;
  event->mSource = mSource;
  event->mDevice = this;

  switch(mType)
  {
  case HueDevice::Type::Group:
    assert(false);
    break;
  case HueDevice::Type::Light:
    #if 0
    hueSource->SetLightValue(mIDInt, value);
    #else
    event->mEventType = (int)HueSource::EventType::SetLightValue;
    event->mEventParam.f = value;
    Worker::QueueMessage(event);
    #endif
    break;
  }

  mValue = value;
}

void HueDevice::UpdateStateFrom(const Device& srcDevice)
{
  Device::UpdateStateFrom(srcDevice);

  #ifdef LAZY_START
  mType = ((HueDevice&)srcDevice).mType;
  #endif
}

//
//
//

HueSource::HueSource(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf)
  : Source(config, curl, jsonBuf, "hue")
{
  mHeaders.Add("Content-Type: application/json");

  if (const ConfigFile::Section* section = config.GetSection(mSectionName))
  {
    if (const char* value = section->GetValue("server"))
      mHub = value;

    if (const char* value = section->GetValue("key"))
      mKey = value;
  }
}

void HueSource::Populate(JsonBuf& jsonBuf, std::vector<Device*>& devices)
{
  assert(mHub.size() && mKey.size()); // TODO:

  PopulateGroups(jsonBuf, devices);
  PopulateLights(jsonBuf, devices);
}

void HueSource::PopulateGroups(JsonBuf& jsonBuf, std::vector<Device*>& devices)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/groups", mHub.c_str(), mKey.c_str());
  std::string json = mCurl.Get(url, &mHeaders);

  if (const json_t* root = jsonBuf.create(json))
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

        HueDevice* device = new HueDevice;
        //device->mIDInt = 256 + atoi(lightId);
        device->mIniID = lightName;
        device->mSourceID = lightId;
        device->mPrettyName = lightName;
        device->mSource = this;

        device->mEnabled = isLightOn;
        if (bri)
          device->mValue = (float)atof(bri) / (float)MaxBrightness;
        else
          device->mValue = isLightOn ? 1.0f : 0.0f;

        device->mType = !strcmp(lightType, "Room") ? HueDevice::Type::Room : HueDevice::Type::Group;

        devices.push_back(device);
      }
    }
  }
}

void HueSource::PopulateLights(JsonBuf& jsonBuf, std::vector<Device*>& devices)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/lights", mHub.c_str(), mKey.c_str());
  std::string response = mCurl.Get(url, &mHeaders);

  if (const json_t* root = jsonBuf.create(response))
  {
    for (const json_t* device = json_getChild(root); device; device = json_getSibling(device))
    {
      const char* lightId = json_getName(device);
      const char* lightName = json_getPropertyValue(device, "name");

      if (const json_t* state = json_getProperty(device, "state"))
      {
        const char* isOn = json_getPropertyValue(state, "on");
        const char* bri = json_getPropertyValue(state, "bri");

        bool isLightOn = (!strcmp(isOn, "true"));

        HueDevice* device = new HueDevice;
        //device->mIDInt = atoi(lightId);
        device->mIniID = lightName;
        device->mSourceID = lightId;
        device->mPrettyName = lightName;
        device->mSource = this;

        device->mEnabled = isLightOn;
        if (bri)
          device->mValue = (float)atof(bri) / (float)MaxBrightness;
        else
          device->mValue = isLightOn ? 1.0f : 0.0f;

        device->mType = HueDevice::Type::Light;

        devices.push_back(device);
      }
    }
  }
}

bool HueSource::QueueCallback(SourceMessage& message, WorkerData& workerData) // TODO: surely const message
{
  #ifdef MESSAGE_DEBUG
  printf("HueSource::QueueCallback()\n");
  #endif
  int deviceID = atoi(message.mDevice->mSourceID.c_str());

  switch((EventType)message.mEventType)
  {
  case EventType::SetGroupEnabled:
    //#ifdef MESSAGE_DEBUG
    printf("HueSource::QueueCallback() SetGroupEnabled %d %d\n", deviceID, message.mEventParam.b);
    //#endif
    SetGroupEnabled(workerData, deviceID, message.mEventParam.b);
    break;
  case EventType::SetLightEnabled:
    //#ifdef MESSAGE_DEBUG
    printf("HueSource::QueueCallback() SetLightEnabled %d %d\n", deviceID, message.mEventParam.b);
    //#endif
    SetLightEnabled(workerData, deviceID, message.mEventParam.b);
    break;
  case EventType::SetLightValue:
    //#ifdef MESSAGE_DEBUG
    printf("HueSource::QueueCallback() SetLightValue %d %.02f\n", deviceID, message.mEventParam.f);
    //#endif
    SetLightValue(workerData, deviceID, message.mEventParam.f);
    break;
  }

  return true;
}

void HueSource::SetGroupEnabled(WorkerData& workerData, int groupID, bool enabled)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/groups/%d/action", mHub.c_str(), mKey.c_str(), groupID);

  char json[512];
  sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

  workerData.mCurl.Put(url, &mHeaders, json);
}

void HueSource::SetLightEnabled(WorkerData& workerData, int lightID, bool enabled)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/lights/%d/state", mHub.c_str(), mKey.c_str(), lightID);

  char json[512];
  sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

  workerData.mCurl.Put(url, &mHeaders, json);
}

void HueSource::SetLightValue(WorkerData& workerData, int lightID, float brightness)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/lights/%d/state", mHub.c_str(), mKey.c_str(), lightID);

  char json[512];
  sprintf(json,"{\"bri\": %d}", (int)(brightness * MaxBrightness));

  workerData.mCurl.Put(url, &mHeaders, json);
}
