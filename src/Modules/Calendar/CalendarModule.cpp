// https://usefulangle.com/post/29/google-calendar-api-create-event-php

#include "Modules/Calendar/CalendarModule.h"
#include "Util/Curl.h"
#include "Util/JsonBuf.h"
#include <time.h>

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

struct Event
{
	std::string mName;
};

struct Day
{
	std::string        mDateText;
	std::vector<Event> mEvents;
};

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
	if (!strlen(token))
		return;
	
	// NestSource::Worker_Populate()
	Curl::Headers headers;
	headers.Add("Content-Type: application/json");
	char headerText[512];
	sprintf(headerText, "Authorization: Bearer %s", token);
	headers.Add(headerText);

	// https://usefulangle.com/post/29/google-calendar-api-create-event-php
	response = curl.Get("https://www.googleapis.com/calendar/v3/users/me/settings/timezone", &headers, true);
	printf("%s\n", response.c_str());

	char timezone[512] = { 0 };
	if (const json_t* json = jsonBuf.create(response))
	{
		if (const char* value = json_getPropertyValue(json, "value"))
		{
			//printf("token=%s\n", value);
			strcpy(timezone, value);
		}
	}

	if (!strlen(timezone))
		return;

	// get calendars
	std::vector<std::string> calendars;

	sprintf(url, "https://www.googleapis.com/calendar/v3/users/me/calendarList?fields=items(id,summary,timeZone)&minAccessRole=owner");
	response = curl.Get(url, &headers, true);
	printf("%s\n", response.c_str());

	char calendar[512] = { 0 };
	if (const json_t* json = jsonBuf.create(response))
		if (const json_t* items = json_getProperty(json, "items"))
			if (items->type == JSON_ARRAY)
				for (const json_t* item = json_getChild(items); item; item = json_getSibling(item))
					if (const char* id = json_getPropertyValue(item, "id"))
						calendars.push_back(id);

	// builds days[] events
	std::vector<Day> days;
	for(std::string& calendar : calendars)
	{
		const char* calendarName = calendar.c_str();

		// get calendar meta (note: not events)	
		sprintf(url, "https://www.googleapis.com/calendar/v3/calendars/%s", calendarName);
		response = curl.Get(url, &headers, true);
		printf("%s\n", response.c_str());

		// calculate date ranges
		time_t now;
		time(&now);

		// get events by day
		// although it's a bit lame to query each day individually, it's much simplier, avoiding
		// - having to parse the events into days
		// - possibly the weird quirk where 'all day' events run into the following day
		const int NumDays = 7;
		const time_t SecondsInDay = 24 * 60 * 60;
		for(int dayIndex = 0; dayIndex < NumDays; ++dayIndex, now += SecondsInDay)
		{
			time_t tMin = now;
			tm tmMin;
			gmtime_r(&tMin, &tmMin); // gmtime aka utc

			tmMin.tm_hour = 0;
			tmMin.tm_min = 0;
			tmMin.tm_sec = 0;

			time_t tMax = mktime(&tmMin) + SecondsInDay - 1;
			tm tmMax;
			gmtime_r(&tMax, &tmMax);

			// https://cplusplus.com/reference/ctime/strftime/
			// %F=date T %T=HMS Z (Z=UTC)
			char strTMin[64], strTMax[64];
			strftime(strTMin, sizeof(strTMin)-1, "%FT%TZ", &tmMin);
			strftime(strTMax, sizeof(strTMax)-1, "%FT%TZ", &tmMax);

			// get calendar events
			sprintf(url, "https://www.googleapis.com/calendar/v3/calendars/%s/events?timeMin=%s&timeMax=%s", 
				calendarName, strTMin, strTMax);
			response = curl.Get(url, &headers, true);
			printf("%s\n", response.c_str());

			// %a=dayOfWeekShort %e=paddedDayOfMonth
			char dayText[64];
			strftime(dayText, sizeof(dayText)-1, "%a %e", &tmMin);

			Day day;
			day.mDateText = dayText;

			if (const json_t* json = jsonBuf.create(response))
				if (const json_t* items = json_getProperty(json, "items"))
					if (items->type == JSON_ARRAY)
						for (const json_t* item = json_getChild(items); item; item = json_getSibling(item))
						{
							// event data: https://developers.google.com/calendar/api/v3/reference/events
							const char* summary = json_getPropertyValue(item, "summary");

							#if 0 // afaics we don't need this, querying by day avoids the problem
							// see "recurrence" definition from link above
							// recurring events appear as the date of the first ever occurrence
							// they can have a variety of frequencies, including some horrible ones: yearly, monthly, weekly, daily
							// as well as intervals, eg. INTERVAL=2 means every other week
							// at time of writing, the only all-day recurring events i need to filter are birthdays, so isYearly will suffice
							bool isYearly = false;
							const json_t* recurrenceRules = json_getProperty(item, "recurrence");
							if (recurrenceRules && recurrenceRules->type == JSON_ARRAY)
								for (const json_t* child = json_getChild(recurrenceRules); child; child = json_getSibling(child))
									if (const char* rule = json_getValue(child))
										if (strstr(rule, "YEARLY"))
											isYearly = true;

							// discard all day events, whose end date is the same as the current date
							// google docs describes end as an '(exclusive) end time'.
							// ie. although the event imo should end at 11:59 on the previous date, 
							//     google says it ends at midnight on the following day, 
							//     so they believe it's techincally part of that days events
							bool valid = true;
							if (const json_t* end = json_getProperty(item, "end"))
							{
								const char* dateTime = json_getPropertyValue(end, "dateTime"); // date and time (no issues)
								const char* date = json_getPropertyValue(end, "date"); // just date, for all day events
								if (date)
								{
									// format 'todays date'
									char testDate[64];
									strftime(testDate, sizeof(testDate)-1, "%F", &tmMin);

									const char* match1 = date;
									const char* match2 = testDate;

									// for yearly recurring events, skip the year
									if (isYearly)
									{
										match1 += 4;
										match2 += 4;
									}

									if (!strcmp(match1, match2))
									{
										valid = false;
									}
								}
							}
							#else
							bool valid = true;
							#endif

							if (valid && summary)
							{
								Event event;
								event.mName = summary;
								day.mEvents.push_back(event);
							}
						}

			days.push_back(day);
		}
	}
}

void CalendarModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
}
