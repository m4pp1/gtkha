#pragma once
#include "common.h"

enum class Page
{
	Light,
	Audio,

	Num
};

const char* GetPageName(const Page page);
