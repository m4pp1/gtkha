#include "nest.h"
#include "curl.h"
#include "ConfigFile.h"

static const char* Server = "smartdevicemanagement.googleapis.com";
static const char* Path = "/v1/enterprises/67297ad4-7913-43ed-aaa2-04a1252abf24/devices";
static const char* ExpectedContentType = "application/json";

void Nest::PopulateState(const ConfigFile& config, Curl& curl, std::vector<State>& nests)
{
	if (const ConfigFile::Section* cfg = config.GetSection("nest"))
	{
		const char* ClientID = cfg->GetValue("ClientID");
		const char* ClientSecret = cfg->GetValue("ClientSecret");
		const char* RefreshToken = cfg->GetValue("RefreshToken");

		if (ClientID && ClientSecret && RefreshToken)
		{
			char path[512];
      sprintf(path, "/oauth2/v4/token?client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token",
          ClientID,
          ClientSecret,
          RefreshToken);

      std::string response = curl.Put(path, nullptr, "", false);
      printf("response: %s\n", response.c_str());
		}
		else
		{
			printf("config section missing values\n"); // TODO: better
		}
	}
	else
		printf("failed to read [nest] from config\n");
}
