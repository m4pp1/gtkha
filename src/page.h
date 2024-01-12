#pragma once
#include "common.h"

enum class Page
{
	Light,
	Audio,
	MPDBrowser,

	Num
};

const char* GetPageName(const Page page);
