#include "Device/Page.h"
#include "Util/ConfigFile.h"

std::vector<Page*> Page::gPages;

void Page::Static_Init()
{
	gPages.clear();
}

void Page::Static_Done()
{
	for(Page* page : gPages)
		delete page;
	gPages.clear();
}

Page* Page::Static_Add(const ConfigFile::Section& section)
{
	Page* page = nullptr;

	if (section.m_name == "page")
	{
		if (const char* name = section.GetValue("name"))
		{
			page = new Page;
			page->mName = name;

			if (const char* value = section.GetValue("icon"))
				page->mIcon = value; // gutter won't have an icon, but probably everything else should

			gPages.push_back(page);
		}
		else
		{
			printf("page section declared without a name\n");
			assert(false);
		}
	}
	else
		assert(false);

	return page;
}

const Page* Page::Static_Find(const char* pageName)
{
	for(const Page* page : gPages)
		if (page->mName == pageName)
			return page;

	return nullptr;
}
