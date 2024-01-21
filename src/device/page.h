#pragma once
#include "common.h"

class ConfigFile;

struct Page
{
	std::string mName;
	// TODO: extend, eg. with icons

	static void Static_Init(const ConfigFile& config);
	static const Page* Static_Find(const char* pageName);

	static std::vector<Page> gPages;
};
