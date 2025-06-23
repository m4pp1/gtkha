#include "Modules/OpenMeteo/Weather.h"
#include "Modules/OpenMeteo/WeatherDescriptions.h"

#include "Util/Curl.h"
#include "Util/JsonBuf.h"

#include <time.h>

static const char* WeatherStatName[] = 
{
	"time",                      // Time. ISO8601
	"temperature_2m",            // TempActual
	"apparent_temperature",      // TempFeelsLike
	"precipitation_probability", // RainChance (0..100)
	"weather_code",              // WMOCode. See bottom of https://open-meteo.com/en/docs
};

// thanks: https://stackoverflow.com/questions/5383439/how-do-i-convert-an-iso-8601-string-to-time-t-in-c
static time_t from_iso8601_utc(const char* dateStr, int* outHour)
{
    struct tm t;
    int success = sscanf(dateStr, "%d-%d-%dT%d:%dZ",
		&t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min);
    if (success != 5) {
        return 0;
    }

	if (outHour)
		*outHour = t.tm_hour;

    /* compensate expected ranges */
    t.tm_year = t.tm_year - 1900;
    t.tm_mon = t.tm_mon - 1;
    t.tm_sec = 0;
    t.tm_wday = 0;
    t.tm_yday = 0;
    t.tm_isdst = 0;

    time_t localTime = mktime(&t);
    time_t utcTime = localTime - timezone;
    return utcTime;
}

const char* GetWeatherDescription(int code, bool isDay)
{
	for(const WeatherData* weather = &gWeather[0]; weather->mWMO != -1; ++weather)
		if (weather->mWMO == code)
			return isDay ? weather->mDescriptionDay : weather->mDescriptionNight;

	return "?";
}

void GetWeatherData(float latitude, float longitude, std::vector<WeatherState>& outData)
{
	const bool debugDumpWeather = false;

	// form query
	Curl curl;
	std::string url = "https://api.open-meteo.com/v1/forecast";

	url += std::string("?latitude=") + std::to_string(latitude);
	url += std::string("&longitude=") + std::to_string(longitude);
	url += std::string("&forecast_days=") + std::to_string(2);
	
	for(int statIndex = 0; statIndex < (int)EWeatherStat::Num; ++statIndex)
		if (statIndex != 0) // time is returned regardless
		{
			url += "&hourly="; // it accepts a comma-separated list, but it's simpler to format if we repeat hourly=
			url += WeatherStatName[statIndex];
		}

	// get data
	std::string result = curl.Get(url.c_str(), nullptr);

	// parse result
	if (result.length())
	{
		JsonBuf jsonBuf;
		if (const json_t* json = jsonBuf.create(result))
		{
			// units we're expecting
			const json_t* hourly_units = json_getProperty(json, "hourly_units");

			// hourly data
			const json_t* hourly = json_getProperty(json, "hourly");
			if (hourly)
			{
				std::vector<WeatherState> datas;

				for(int statIndex = 0; statIndex < (int)EWeatherStat::Num; ++statIndex)
				{
					const char* statName = WeatherStatName[statIndex];
					if (const json_t* items = json_getProperty(hourly, statName))
					{
						int itemIndex = 0;
						for (const json_t* item = json_getChild(items); item; item = json_getSibling(item), ++itemIndex)
						{
							const char* text = json_getValue(item);

							if (statIndex == 0)
							{
								datas.resize(itemIndex + 1);
							}

							WeatherState& data = datas[itemIndex];
							data.mValue[statIndex] = text;

							//printf("%s\n", text);
						}
					}
				}

			    time_t now = time(0);
				bool found = false;

				bool show = false;
				for(const WeatherState& data : datas)
				{
					bool isDay = false;

					for(int statIndex = 0; statIndex < (int)EWeatherStat::Num; ++statIndex)
					{
						const char* value = data.mValue[statIndex].c_str();
						if (statIndex == (int)EWeatherStat::Time)
						{
							int hour;
							time_t t2 = from_iso8601_utc(value, &hour);

							if (t2 >= now && !found)
							{
								show = true;
								found = true;
							}

							// bbc weather defines day to start at 8am, night starts at 8pm
							if (hour >= 8 && hour < 20)
								isDay = true;

							if (debugDumpWeather) printf("%c ", show ? '>' : ' ');
						}
						else if (statIndex == (int)EWeatherStat::WMOCode)
						{
							int code = atoi(value);
							if (const char* text = GetWeatherDescription(code, true))
							{
								if (debugDumpWeather) printf("%d=", code);
								value = text;
							}
						}

						if (debugDumpWeather) printf("%s,", value);
					}
					if (debugDumpWeather) printf("\n");

					if (show)
					{
						outData.push_back(data);
						outData.back().mIsDay = isDay;
					}
				}
			}
		}
	}
}
