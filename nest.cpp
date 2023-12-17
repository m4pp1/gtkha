#include "nest.h"
#include "curl.h"
#include "ConfigFile.h"
#include "tiny-json.h"

static const char* Server = "https://smartdevicemanagement.googleapis.com";
static const char* Path = "/v1/enterprises/67297ad4-7913-43ed-aaa2-04a1252abf24/devices"; // TODO:
static const char* ExpectedContentType = "application/json";

static const size_t MaxNodes = 512;
static json_t gNodes[MaxNodes];

static std::string gClientID;
static std::string gClientSecret;
static std::string gRefreshToken;
static std::string gBearerToken; // TODO: this will periocially expire

void Nest::Init(const ConfigFile& config, Curl& curl)
{
	if (const ConfigFile::Section* cfg = config.GetSection("nest"))
	{
		gClientID = cfg->GetValue("ClientID");
		gClientSecret = cfg->GetValue("ClientSecret");
		gRefreshToken = cfg->GetValue("RefreshToken");

		if (gClientID.size() && gClientSecret.size() && gRefreshToken.size())
		{
			char url[512];
      sprintf(url, "https://www.googleapis.com/oauth2/v4/token?client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token",
          gClientID.c_str(),
          gClientSecret.c_str(),
          gRefreshToken.c_str());

      std::string response = curl.Put(url, nullptr, "", false);
      //printf("response: %s\n", response.c_str());

	  	if (const json_t* json = json_create(const_cast<char*>(response.c_str()), gNodes, MaxNodes))
	  	{
        if (const char* access_token = json_getPropertyValue(json, "access_token"))
        {
		  		printf("token:%s\n", access_token);
		  		gBearerToken = access_token;
        }
	  	}
		}
		else
			printf("config section missing values\n"); // TODO: better
	}
	else
		printf("failed to read [nest] from config\n");
}

void Nest::PopulateState(Curl& curl, std::vector<Thermostat>& thermostats)
{
	assert(gBearerToken.length());

	Curl::Headers headers;
	headers.Add("Content-Type: application/json");
	char headerText[512];
	sprintf(headerText, "Authorization: Bearer %s", gBearerToken.c_str());
	headers.Add(headerText);

	char url[512];
	sprintf(url, "%s/%s", Server, Path);

	std::string response = curl.Get(url, &headers, true);
  //printf("response: %s\n", response.c_str());

  if (const json_t* json = json_create(const_cast<char*>(response.c_str()), gNodes, MaxNodes))
  {
    if (const json_t* devices = json_getChild(json))
    {
      if (devices->type == JSON_ARRAY)
      {
        for (const json_t* device = json_getChild(devices); device; device = json_getSibling(device))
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
							Thermostat thermostat;
              strcpy/*_s*/(thermostat.mID, deviceID);
              strcpy/*_s*/(thermostat.mName, humanName);
              thermostat.mCurrent = currTempFloat;
              thermostat.mTarget = targetTempFloat;

              thermostats.push_back(thermostat);
            }
          }
        }
      }
    }
  }
}

void Nest::SetTarget(Curl& curl, const char* deviceID, float target)
{
	assert(gBearerToken.length());

	// TODO: tbh we could cache these, instead of storing the gBearerToken
	Curl::Headers headers;
	headers.Add("Content-Type: application/json");
	char headerText[512];
	sprintf(headerText, "Authorization: Bearer %s", gBearerToken.c_str());
	headers.Add(headerText);

const char* mDeviceID = "enterprises/67297ad4-7913-43ed-aaa2-04a1252abf24/devices/AVPHwEt5hGahV4QZsDJEO8r_n7tqoG96JKJJk7qL9nUbvu202TLpuvFv3w0ttekdOgCo71CBNyxQpOtyJ8kJGoktTGEojQ";

  // https://developers.google.com/nest/device-access/traits/device/thermostat-temperature-setpoint
  char url[4096];
  sprintf(url, "%s/v1/%s:executeCommand", Server, /*deviceID*/mDeviceID);
  char json[4096];
  sprintf(json, 
    "{\n"
      "\"command\" : \"sdm.devices.commands.ThermostatTemperatureSetpoint.SetHeat\",\n"
      "\"params\" : {\n"
        "\"heatCelsius\" : %f\n"
      "}\n"
    "}",
    target);

  printf("sending %s to %s\n", json, url);
  std::string response = curl.Put(url, &headers, json, false);
  printf("response: %s\n", response.c_str());
}
