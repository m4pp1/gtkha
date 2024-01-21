#include "device/page.h"
#include "util/ConfigFile.h"

std::vector<Page> Page::gPages;

void Page::Static_Init(const ConfigFile& config)
{
	gPages.clear();

	for(const ConfigFile::Section& section : config.GetSections())
	{
		if (section.m_name == "page")
		{
			if (const char* name = section.GetValue("name"))
			{
				Page page;
				page.mName = name;
				gPages.push_back(page);
			}
		}
		// TODO: else something
	}
}

const Page* Page::Static_Find(const char* pageName)
{
	int index = 0;
	for(const Page& page : gPages)
	{
		if (page.mName == pageName)
			return &page;

		index++;
	}

	return nullptr;
}
