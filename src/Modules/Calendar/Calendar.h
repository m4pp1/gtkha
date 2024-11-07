#pragma once
#include "common.h"

struct Event
{
	std::string mName;
	int         mID = -1;
	int         mForegroundColor = -1;
	int         mBackgroundColor = -1;
};

struct Day
{
	std::string        mDateText;
	std::vector<Event> mEvents;
};

bool ReadEvents(const char* clientID, const char* clientSecret, const char* refreshToken, std::vector<Day>& days);
