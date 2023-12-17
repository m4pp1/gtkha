// hue
// - api test: http://192.168.86.28/debug/clip.html
// - primer: https://tigoe.github.io/hue-control/
// - console: https://gist.github.com/wido/4e9ea46c628a1c84f049d77c27e37848

#include "hue.h"
#include "ConfigFile.h"
#include "tiny-json.h"
//#include "json.h"
#include "curl.h"
#include <assert.h>
#include <string.h>

const int MaxBrightness = 254; // from docs

char gHub[256];
char gKey[256];
Curl::Headers gHeaders;
std::vector<std::string> gIgnoreNames;

static const size_t MaxNodes = 512;
static json_t gNodes[MaxNodes];

void Hue::Init(ConfigFile& config)
{
  gHeaders.Add("Content-Type: application/json");

  if (const ConfigFile::Section* section = config.GetSection("hue"))
  {
    if (const char* value = section->GetValue("server"))
      strcpy(gHub, value);

    if (const char* value = section->GetValue("key"))
      strcpy(gKey, value);

    for(const ConfigFile::KeyValue& keyValue : section->m_keys)
      if (keyValue.m_key == "ignore")
      {
        //printf("adding ignore [%s]\n", keyValue.m_value.c_str());
        gIgnoreNames.push_back(keyValue.m_value);
      }
  }
}

bool ShouldIgnore(const char* name)
{
  for(const std::string& ignore : gIgnoreNames)
    if (ignore == name)
      return true;
  return false;
}

void Hue::PopulateGroups(Curl& curl, std::vector<Light>& lights)
{
  assert(*gHub && *gKey); // TODO:
  char url[512];
  sprintf(url, "https://%s/api/%s/groups", gHub, gKey);
  std::string json = curl.Get(url, &gHeaders);

#if 1
  if (const json_t* root = json_create(const_cast<char*>(json.c_str()), gNodes, MaxNodes))
  {
    for (const json_t* device = json_getChild(root); device; device = json_getSibling(device))
    {
      const char* lightId = json_getName(device);
      const char* lightName = json_getPropertyValue(device, "name");
      const char* lightType = json_getPropertyValue(device, "type");

      if (ShouldIgnore(lightName))
        continue;

      if (lightType && (!strcmp(lightType, "Room") || !strcmp(lightType, "LightGroup")))
      {
        const json_t* state = json_getProperty(device, "state");
        const char* anyOn = json_getPropertyValue(state, "any_on");
        const json_t* action = json_getProperty(device, "action");
        const char* bri = json_getPropertyValue(action, "bri");

        bool isLightOn = (!strcmp(anyOn, "true"));

        Light light;
        light.mType = !strcmp(lightType, "Room") ? Light::Type_Room : Light::Type_LightGroup;
        light.mID = atoi(lightId);
        strcpy/*_s*/(light.mName, lightName);
        light.mIsOn = isLightOn;
        if (bri)
          light.mBrightness = (float)atof(bri) / (float)MaxBrightness;
        else
          light.mBrightness = isLightOn ? 1.0f : 0.0f;

        lights.push_back(light);
      }
    }

    struct Help
    {
      static int Comparitor(const void* v1, const void* v2)
      {
        Light* l = (Light*)v1;
        Light* r = (Light*)v2;

        return l->mType - r->mType;
      }
    };
    qsort(&lights[0], lights.size(), sizeof(lights[0]), Help::Comparitor);
  }
#else
  if (JsonNode* root = DecodeJson(json.c_str()))
  {
    for (size_t i = 0; i < root->pairs.size(); ++i)
    {
      const JsonPair* pair = root->pairs[i];
      assert(pair->isChild && pair->child);

      const char* lightId = pair->key;
      const JsonNode* lightNode = pair->child;

      const JsonPair* lightType = lightNode->FindKeyValue("type");
      if (lightType && (!strcmp(lightType->value, "Room") || !strcmp(lightType->value, "LightGroup")))
      {
        const JsonPair* lightName = lightNode->FindKeyValue("name");

        const JsonPair* lightState = lightNode->FindChild("state");
        const JsonPair* anyOn = lightState->child->FindKeyValue("any_on");

        const JsonPair* action = lightNode->FindChild("action");
        const JsonPair* bri = action->child->FindKeyValue("bri");

        bool isLightOn = (!strcmp(anyOn->value, "true"));

        Light light;
        light.mType = !strcmp(lightType->value, "Room") ? Light::Type_Room : Light::Type_LightGroup;
        light.mID = atoi(lightId);
        strcpy/*_s*/(light.mName, lightName->value);
        light.mIsOn = isLightOn;
        if (bri)
          light.mBrightness = (float)atof(bri->value) / (float)MaxBrightness;
        else
          light.mBrightness = isLightOn ? 1.0f : 0.0f;

        lights.push_back(light);
      }
    }

    struct Help
    {
      static int Comparitor(const void* v1, const void* v2)
      {
        Light* l = (Light*)v1;
        Light* r = (Light*)v2;

        return l->mType - r->mType;
      }
    };
    
    qsort(&lights[0], lights.size(), sizeof(lights[0]), Help::Comparitor);
  }
#endif
}

void Hue::PopulateLights(Curl& curl, std::vector<Light>& lights)
{
  assert(*gHub && *gKey); // TODO:
  char url[512];
  sprintf(url, "https://%s/api/%s/lights", gHub, gKey);
  std::string response = curl.Get(url, &gHeaders);
#if 1
  //printf("PopulateLights: %s\n", response.c_str());

  if (const json_t* root = json_create(const_cast<char*>(response.c_str()), gNodes, MaxNodes))
  {
    for (const json_t* device = json_getChild(root); device; device = json_getSibling(device))
    {
      const char* lightId = json_getName(device);
      const char* lightName = json_getPropertyValue(device, "name");

      //printf("got [%s]\n", lightName);

      if (ShouldIgnore(lightName))
        continue;

      if (const json_t* state = json_getProperty(device, "state"))
      {
        const char* isOn = json_getPropertyValue(state, "on");
        const char* bri = json_getPropertyValue(state, "bri");

        bool isLightOn = (!strcmp(isOn, "true"));

        Light light;
        light.mType = Light::Type_Light;
        light.mID = atoi(lightId);
        strcpy/*_s*/(light.mName, lightName);
        light.mIsOn = isLightOn;
        if (bri)
          light.mBrightness = (float)atof(bri) / (float)MaxBrightness;
        else
          light.mBrightness = isLightOn ? 1.0f : 0.0f;

        lights.push_back(light);
      }
    }
  }
#else
  if (JsonNode* root = DecodeJson(json.c_str()))
  {
    for (size_t i = 0; i < root->pairs.size(); ++i)
    {
      const JsonPair* pair = root->pairs[i];
      assert(pair->isChild && pair->child);

      const char* lightId = pair->key;
      const JsonNode* lightNode = pair->child;
      assert(lightNode);

      {
        const JsonPair* lightName = lightNode->FindKeyValue("name");
        assert(lightName);

        const JsonPair* lightState = lightNode->FindChild("state");
        assert(lightState->child);
        const JsonPair* isOn = lightState->child->FindKeyValue("on");
        const JsonPair* bri = lightState->child->FindKeyValue("bri");

        assert(isOn);
        bool isLightOn = (!strcmp(isOn->value, "true"));

        Light light;
        light.mType = Light::Type_Light;
        light.mID = atoi(lightId);
        strcpy/*_s*/(light.mName, lightName->value);
        light.mIsOn = isLightOn;
        if (bri)
          light.mBrightness = (float)atof(bri->value) / (float)MaxBrightness;
        else
          light.mBrightness = isLightOn ? 1.0f : 0.0f;

        lights.push_back(light);
      }
    }
  }
#endif
}

void Hue::SetGroupState(Curl& curl, const int groupID, const bool enabled)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/groups/%d/action", gHub, gKey, groupID);

  char json[512];
  sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

  curl.Put(url, &gHeaders, json);
}

void Hue::SetLightState(Curl& curl, const int lightID, const bool enabled)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/lights/%d/state", gHub, gKey, lightID);

  char json[512];
  sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

  curl.Put(url, &gHeaders, json);
}

void Hue::SetLightBrightness(Curl& curl, const int lightID, const float brightness)
{
  char url[512];
  sprintf(url, "https://%s/api/%s/lights/%d/state", gHub, gKey, lightID);

  char json[512];
  sprintf(json,"{\"bri\": %d}", (int)(brightness * MaxBrightness));

  curl.Put(url, &gHeaders, json);
}
