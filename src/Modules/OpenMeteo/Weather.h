#pragma once
#include "common.h"

#include <array>

enum class EWeatherStat
{
	Time,
	TempActual,
	TempFeelsLike,
	RainChance,
	WMOCode,

	Num
};

// set of readings for a time (fka: WeatherData, but I used that name already ;P)
struct WeatherState
{
	std::array<const char*, (int)EWeatherStat::Num> mValue;
	bool mIsDay = true;

	WeatherState()
	{
		for(int i = 0; i < (int)EWeatherStat::Num; ++i)
			mValue[i] = nullptr;
	}
};

void GetWeatherData(float latitude, float longitude, std::vector<WeatherState>& outData);
const char* GetWeatherDescription(int code, bool isDay);
