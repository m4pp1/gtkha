#pragma once
#include "common.h"

struct Event
{
	std::string mName;
};

struct Day
{
	std::string        mDateText;
	std::vector<Event> mEvents;
};

bool ReadEvents(const char* clientID, const char* clientSecret, const char* refreshToken, std::vector<Day>& days);
