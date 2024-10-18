#pragma once
#include "common.h"

struct WeatherData
{
	int         mWMO;
	const char* mDescriptionDay;
	const char* mDescriptionNight;
};

extern WeatherData gWeather[];
