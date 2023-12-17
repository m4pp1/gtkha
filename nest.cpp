#include "nest.h"
#include "curl.h"
#include "ConfigFile.h"
#include "tiny-json.h"

static const char* Server = "https://smartdevicemanagement.googleapis.com";
static const char* Path = "/v1/enterprises/67297ad4-7913-43ed-aaa2-04a1252abf24/devices"; // TODO:
static const char* ExpectedContentType = "application/json";

static const size_t MaxNodes = 512;
static json_t gNodes[MaxNodes];

void Nest::PopulateState(const ConfigFile& config, Curl& curl, std::vector<Thermostat>& thermostats)
{
	if (const ConfigFile::Section* cfg = config.GetSection("nest"))
	{
		const char* ClientID = cfg->GetValue("ClientID");
		const char* ClientSecret = cfg->GetValue("ClientSecret");
		const char* RefreshToken = cfg->GetValue("RefreshToken");

		if (ClientID && ClientSecret && RefreshToken)
		{
			char url[512];
      sprintf(url, "https://www.googleapis.com/oauth2/v4/token?client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token",
          ClientID,
          ClientSecret,
          RefreshToken);

      std::string response = curl.Put(url, nullptr, "", false);
      //printf("response: %s\n", response.c_str());

	  	if (const json_t* json = json_create(const_cast<char*>(response.c_str()), gNodes, MaxNodes))
	  	{
        if (const char* access_token = json_getPropertyValue(json, "access_token"))
        {
		  		printf("token:%s\n", access_token);
		  		Get(curl, access_token, thermostats);
        }
	  	}
		}
		else
		{
			printf("config section missing values\n"); // TODO: better
		}
	}
	else
		printf("failed to read [nest] from config\n");
}

std::string Nest::Get(Curl& curl, const char* bearerToken, std::vector<Thermostat>& thermostats)
{
	Curl::Headers headers;
	headers.Add("Content-Type: application/json");
	char headerText[512];
	sprintf(headerText, "Authorization: Bearer %s", bearerToken);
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

  for(const Thermostat& thermostat : thermostats)
  {
  	printf("%s [%s]: curr:%.02f target:%.02f\n", 
  		thermostat.mID, thermostat.mName, thermostat.mCurrent, thermostat.mTarget);
  }

  return response;
}
