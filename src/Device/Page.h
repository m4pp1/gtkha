#pragma once
#include "common.h"
#include "Util/ConfigLoader.h"

struct Page
{
	std::string mName;
	std::string mIcon;

	static void Static_Init();
	static void Static_Done();

	static Page* Static_Add(const ConfigLoader& loader);
	static const Page* Static_Find(const char* pageName);

	static std::vector<Page*> gPages;
};
