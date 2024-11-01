// https://usefulangle.com/post/29/google-calendar-api-create-event-php

#include "Modules/Calendar/CalendarModule.h"
#include "Modules/Calendar/Calendar.h"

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
	std::vector<Day> days;
	ReadEvents(gClientID, gClientSecret, gRefreshToken, days);
}

void CalendarModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
}
