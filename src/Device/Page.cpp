#include "Device/Page.h"
#include "Util/ConfigFile.h"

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

				if (const char* value = section.GetValue("icon"))
					page.mIcon = value;

				gPages.push_back(page);
			}
			else
			{
				printf("page section declared without a name\n");
				assert(false);
			}
		}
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
