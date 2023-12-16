// hue
// - api test: http://192.168.86.28/debug/clip.html
// - primer: https://tigoe.github.io/hue-control/
// - console: https://gist.github.com/wido/4e9ea46c628a1c84f049d77c27e37848

#include "hue.h"
#include "json.h"
#include "curl.h"
#include <assert.h>
#include <string.h>

const int MaxBrightness = 254; // from docs

void Hue::PopulateGroups(Curl& curl, std::vector<Light>& lights)
{
  std::string json = curl.Get("groups");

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
}

void Hue::PopulateLights(Curl& curl, std::vector<Light>& lights)
{
  std::string json = curl.Get("lights");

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
}

void Hue::SetGroupState(Curl& curl, const int groupID, const bool enabled)
{
  char path[512];
  sprintf(path,"groups/%d/action", groupID);

  char json[512];
  sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

  curl.PutJson(path, json);
}

void Hue::SetLightState(Curl& curl, const int lightID, const bool enabled)
{
  char path[512];
  sprintf(path,"lights/%d/state", lightID);

  char json[512];
  sprintf(json,"{\"on\": %s}", enabled ? "true" : "false");

  curl.PutJson(path, json);
}

void Hue::SetLightBrightness(Curl& curl, const int lightID, const float brightness)
{
  char path[512];
  sprintf(path,"lights/%d/state", lightID);

  char json[512];
  sprintf(json,"{\"bri\": %d}", (int)(brightness * MaxBrightness));

  curl.PutJson(path, json);
}
