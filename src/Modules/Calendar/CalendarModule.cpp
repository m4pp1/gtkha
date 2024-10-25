// https://usefulangle.com/post/29/google-calendar-api-create-event-php

#include "Modules/Calendar/CalendarModule.h"
#include "Util/Curl.h"
#include "Util/JsonBuf.h"

REGISTER_MODULE_FACTORY(Calendar, CalendarModule, CalendarModule);

char gClientID[256];
char gClientSecret[256];
char gRefreshToken[256];

// interim terrible hack because Modules don't get passed secrets
// TODO: better validation
void CalendarModule::InitSecrets(const SecretsReader& secretsReader)
{
	const char* section = "calendar";

	if (const char* value = secretsReader.GetValue(section, "clientID"))
		strcpy(gClientID, value);
	else assert(false);

	if (const char* value = secretsReader.GetValue(section, "clientSecret"))
		strcpy(gClientSecret, value);
	else assert(false);

	// weirdly it seems tolerant of this not having been through urlencode
	if (const char* value = secretsReader.GetValue(section, "refreshToken"))
		strcpy(gRefreshToken, value);
	else assert(false);
}

CalendarModule::CalendarModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: Module(moduleConfig, transientConfig)
{
	assertm(strlen(gClientID) && strlen(gClientSecret) && strlen(gRefreshToken), "CalendarModule::InitSecrets() not called\n");

	JsonBuf jsonBuf;
	Curl curl;
	char token[512] = {0};

	// from creating an app, as described here: https://usefulangle.com/post/29/google-calendar-api-create-event-php
	const char* clientID = gClientID;
	const char* clientSecret = gClientSecret;

	// for getting a refresh token, see scripts/auth/
	// - dumpcode.php describes how to set up a web server
	// - run the two other scripts in sequence, following instruction (mainly in the .sh files)
	// you should get some json returned, the refresh_token is our refreshToken
	const char* refreshToken = gRefreshToken;

	// from: void NestSource::Worker_RefreshBearerToken(DeviceMessageWorkerData& workerData)
	char url[512];
	sprintf(url, "https://oauth2.googleapis.com/token?client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token",
		clientID,
		clientSecret,
		refreshToken);
	printf("%s\n", url);

	std::string response = curl.Put(url, nullptr, "", false);
	printf("response: %s\n", response.c_str());

	if (const json_t* json = jsonBuf.create(response))
	{
		if (const char* access_token = json_getPropertyValue(json, "access_token"))
		{
			printf("token=%s\n", access_token);
			strcpy(token, access_token);
		}
	}

	// any placeholder use of the api
	if (strlen(token))
	{
		// NestSource::Worker_Populate()
		Curl::Headers headers;
		headers.Add("Content-Type: application/json");
		char headerText[512];
		sprintf(headerText, "Authorization: Bearer %s", token);
		headers.Add(headerText);

		// https://usefulangle.com/post/29/google-calendar-api-create-event-php
		std::string response = curl.Get("https://www.googleapis.com/calendar/v3/users/me/settings/timezone", &headers, true);
		printf("%s\n", response.c_str());
	}
}

void CalendarModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
}
