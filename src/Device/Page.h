#pragma once
#include "common.h"

class ConfigFile;

struct Page
{
	std::string mName;
	std::string mIcon;

	static void Static_Init(const ConfigFile& config);
	static const Page* Static_Find(const char* pageName);

	static std::vector<Page> gPages;
};
