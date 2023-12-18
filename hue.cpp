// hue
// - api test: http://192.168.86.28/debug/clip.html
// - primer: https://tigoe.github.io/hue-control/
// - console: https://gist.github.com/wido/4e9ea46c628a1c84f049d77c27e37848

#include "hue.h"
#include "ConfigFile.h"
#include "tiny-json.h"
#include "curl.h"

const int MaxBrightness = 254; // from docs

static const size_t MaxNodes = 512;
static json_t gNodes[MaxNodes];

HueSource::HueSource(const ConfigFile& config, Curl& curl)
  : Source(config, curl)
{
  mHeaders.Add("Content-Type: application/json");

  if (const ConfigFile::Section* section = config.GetSection("hue"))
  {
    if (const char* value = section->GetValue("server"))
      mHub = value;

    if (const char* value = section->GetValue("key"))
      mKey = value;

    for(const ConfigFile::KeyValue& keyValue : section->m_keys)
      if (keyValue.m_key == "add")
        mEnabledNames.push_back(keyValue.m_value);
  }
}

void HueSource::Populate(std::vector<Device*>& devices)
{
  assert(mHub.size() && mKey.size()); // TODO:

  PopulateGroups(devices);
  PopulateLights(devices);
}

void HueSource::Cmd_SetEnabled(const Device& device, bool enabled)
{
  const HueDevice& hueDevice = (const HueDevice&)device;

  switch(hueDevice.mType)
  {
  case HueDevice::Type::Group:
    SetGroupEnabled(device.mIDInt, enabled);
    break;
  case HueDevice::Type::Light:
    SetLightEnabled(device.mIDInt, enabled);
    break;
  }
}

void HueSource::Cmd_SetValue(const Device& device, float value)
{
  const HueDevice& hueDevice = (const HueDevice&)device;

  switch(hueDevice.mType)
  {
  case HueDevice::Type::Group:
    assert(false);
    break;
  case HueDevice::Type::Light:
    SetLightValue(device.mIDInt, value);
    break;
  }
}

void HueSource::UI_GetState(const Device& device, UIState& uiState)
{
  uiState.mEnableButtonPressed = device.mEnabled;
  uiState.mValueButtonEnabled = device.mEnabled;
  uiState.mValue = device.mValue;
}

void HueSource::UI_ClickEnabled(const Device& device, UIState& uiState)
{
  uiState.mValueButtonEnabled = uiState.mEnableButtonPressed;
}

void HueSource::UI_SetValue(const Device& device, UIState& uiState)
{
}

void HueSource::PopulateGroups(std::vector<Device*>& devices)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/groups", mHub.c_str(), mKey.c_str());
  std::string json = mCurl.Get(url, &mHeaders);

  if (const json_t* root = json_create(const_cast<char*>(json.c_str()), gNodes, MaxNodes))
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
        device->mIDInt = 256 + atoi(lightId);
        device->mIDStr = lightId;
        device->mName = lightName;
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

void HueSource::PopulateLights(std::vector<Device*>& devices)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/lights", mHub.c_str(), mKey.c_str());
  std::string response = mCurl.Get(url, &mHeaders);

  if (const json_t* root = json_create(const_cast<char*>(response.c_str()), gNodes, MaxNodes))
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
        device->mIDInt = atoi(lightId);
        device->mIDStr = lightId;
        device->mName = lightName;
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

void HueSource::SetGroupEnabled(int groupID, bool enabled)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/groups/%d/action", mHub.c_str(), mKey.c_str(), groupID);

  char json[512];
  sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

  mCurl.Put(url, &mHeaders, json);
}

void HueSource::SetLightEnabled(int lightID, bool enabled)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/lights/%d/state", mHub.c_str(), mKey.c_str(), lightID);

  char json[512];
  sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

  mCurl.Put(url, &mHeaders, json);
}

void HueSource::SetLightValue( int lightID, float brightness)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/lights/%d/state", mHub.c_str(), mKey.c_str(), lightID);

  char json[512];
  sprintf(json,"{\"bri\": %d}", (int)(brightness * MaxBrightness));

  mCurl.Put(url, &mHeaders, json);
}
