#pragma once
#include "common.h"

enum class Page
{
	Light,
	Audio,
	Play,

	Num
};

const char* GetPageName(const Page page);
const Page GetPageByName(const char* findPageName);
