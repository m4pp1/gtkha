#include "nest.h"
#include "curl.h"
#include "ConfigFile.h"
#include "json.h"

static const char* Server = "https://smartdevicemanagement.googleapis.com";
static const char* Path = "/v1/enterprises/67297ad4-7913-43ed-aaa2-04a1252abf24/devices"; // TODO:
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
			char url[512];
      sprintf(url, "https://www.googleapis.com/oauth2/v4/token?client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token",
          ClientID,
          ClientSecret,
          RefreshToken);

      std::string response = curl.Put(url, nullptr, "", false);
      printf("response: %s\n", response.c_str());

		  if (JsonNode* root = DecodeJson(response.c_str()))
		  {
		  	const JsonPair* pair = root->FindKeyValue("access_token");
		  	if (pair)
		  	{
		  		printf("token:%s\n", pair->value);
		  		Get(curl, pair->value);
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

std::string Nest::Get(Curl& curl, const char* bearerToken)
{
#if 0	
	char headerText[512];
	sprintf(headerText, 
		"Content-Type: application/json\r\n"
 		"Authorization: Bearer %s\r\n", bearerToken);

	Curl::Headers headers;
	headers.Add(headerText);
#else
	Curl::Headers headers;
	headers.Add("Content-Type: application/json");

	char headerText[512];
	sprintf(headerText, "Authorization: Bearer %s", bearerToken);
	headers.Add(headerText);
#endif	

	char url[512];
	sprintf(url, "%s/%s", Server, Path);

	std::string response = curl.Get(url, &headers, true);
  printf("response: %s\n", response.c_str());

  return response;
}
