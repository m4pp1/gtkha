// primer: https://usefulangle.com/post/29/google-calendar-api-create-event-php
// api docs: https://developers.google.com/calendar/api/v3/reference

#include "Modules/Calendar/Calendar.h"
#include "Util/Curl.h"
#include "Util/JsonBuf.h"
#include "Util/CRC32.h"
#include <time.h>

// note: Nest implementation caches the bearer token, I haven't bothered here
bool ReadEvents(const char* clientID, const char* clientSecret, const char* refreshToken, std::vector<Day>& days)
{
	const bool verbose = false;

	assert(strlen(clientID) && strlen(clientSecret) && strlen(refreshToken));

	JsonBuf jsonBuf;
	Curl curl;
	char token[512] = {0};

	// for getting a refresh token, see scripts/auth/
	// - dumpcode.php describes how to set up a web server
	// - run the two other scripts in sequence, following instruction (mainly in the .sh files)
	// you should get some json returned, the refresh_token is our refreshToken

	// see also: void NestSource::Worker_RefreshBearerToken(DeviceMessageWorkerData& workerData)
	char url[512];
	sprintf(url, "https://oauth2.googleapis.com/token?client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token",
		clientID,
		clientSecret,
		refreshToken);
	if (verbose) printf("%s\n", url);

	std::string backupResponse; // json parsing is destructive
	std::string response = curl.Put(url, nullptr, "", false);
	if (verbose) printf("response: %s\n", response.c_str());

	backupResponse = response;
	if (const json_t* json = jsonBuf.create(response))
	{
		if (const char* access_token = json_getPropertyValue(json, "access_token"))
		{
			if (verbose) printf("token=%s\n", access_token);
			strcpy(token, access_token);
		}
	}

	if (!strlen(token))
	{
		printf("calendar - refresh token failed: %s\n", backupResponse.c_str());
		return false;
	}

	// setup headers
	Curl::Headers headers;
	headers.Add("Content-Type: application/json");
	char headerText[512];
	sprintf(headerText, "Authorization: Bearer %s", token);
	headers.Add(headerText);

	// get timezone
	response = curl.Get("https://www.googleapis.com/calendar/v3/users/me/settings/timezone", &headers, true);
	if (verbose) printf("%s\n", response.c_str());

	backupResponse = response;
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
	{
		printf("calendar - get timezone failed: %s\n", backupResponse.c_str());
		return false;
	}

	// get calendars
	std::vector<std::string> calendars;

	sprintf(url, "https://www.googleapis.com/calendar/v3/users/me/calendarList?fields=items(id,summary,timeZone)&minAccessRole=owner");
	response = curl.Get(url, &headers, true);
	if (verbose) printf("%s\n", response.c_str());

	char calendar[512] = { 0 };
	if (const json_t* json = jsonBuf.create(response))
		if (const json_t* items = json_getProperty(json, "items"))
			if (items->type == JSON_ARRAY)
				for (const json_t* item = json_getChild(items); item; item = json_getSibling(item))
					if (const char* id = json_getPropertyValue(item, "id"))
						calendars.push_back(id);

	// get colors
	struct Color
	{
		int foreground = 0;
		int background = 0;
	};
	std::map<int,Color> colors;

	sprintf(url, "https://www.googleapis.com/calendar/v3/colors");
	response = curl.Get(url, &headers, true);
	if (verbose) printf("%s\n", response.c_str());

	if (const json_t* json = jsonBuf.create(response))
	{
		if (const json_t* items = json_getProperty(json, "event"))
			if (items->type == JSON_OBJ)
				for (const json_t* item = json_getChild(items); item; item = json_getSibling(item))
				{
					if (const char* key = json_getName(item))
					{
						int index = atoi(key);
						Color color;

						if (const char* value = json_getPropertyValue(item, "foreground"))
							if (*value == '#')
								color.foreground = strtol(value + 1, nullptr, 16);

						if (const char* value = json_getPropertyValue(item, "background"))
							if (*value == '#')
								color.background = strtol(value + 1, nullptr, 16);

						if (color.foreground && color.background)
							colors.insert(std::pair<int,Color>(index, color));
					}
				}
	}

	// builds days[] events
	for(std::string& calendar : calendars)
	{
		const char* calendarName = calendar.c_str();

		// get calendar meta (note: not events)	
		sprintf(url, "https://www.googleapis.com/calendar/v3/calendars/%s", calendarName);
		response = curl.Get(url, &headers, true);
		if (verbose) printf("%s\n", response.c_str());

		// calculate date ranges
		time_t now;
		time(&now);

		// get events by day
		// although it's a bit lame to query each day individually, it's much simplier, avoiding
		// - having to parse the events into days
		// - the weird quirk where 'all day' events run into the following day (end is 'exclusive')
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
			if (verbose) printf("%s\n", response.c_str());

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
							if (const char* summary = json_getPropertyValue(item, "summary"))
							{
								const char* id = json_getPropertyValue(item, "id");
								assert(id);

								Event event;
								event.mName = summary;
								event.mID = crc32_bitwise(id, strlen(id)); // imperfect, but hopefully sufficient

								if (const char* colorID = json_getPropertyValue(item, "colorId"))
								{
									int colorIndex = atoi(colorID);
									if (colors.find(colorIndex) != colors.end())
									{
										event.mForegroundColor = colors[colorIndex].foreground;
										event.mBackgroundColor = colors[colorIndex].background;
									}
								}

								day.mEvents.push_back(event);
							}
						}

			days.push_back(day);
		}
	}

	return true;
}
