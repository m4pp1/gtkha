#include "device/page.h"

const char* GetPageName(const Page page)
{
	switch(page)
	{
	case Page::Light: return "Light";
	case Page::Audio: return "Audio";
	case Page::Play: return "Play";
	}
	assert(false);
	return nullptr;
}

const Page GetPageByName(const char* findPageName)
{
	for(int i = 0; i < (int)Page::Num; ++i)
	{
		const char* pageName = GetPageName((Page)i);
		if (!strcmp(pageName, findPageName))
			return (Page)i;
	}
	assert(false);
	return Page::Num;
}
