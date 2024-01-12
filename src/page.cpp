#include "page.h"

const char* GetPageName(const Page page)
{
	switch(page)
	{
	case Page::Light: return "Light";
	case Page::Audio: return "Audio";
	case Page::MPDBrowser: return "Browser"; // not a good name
	}
	assert(false);
	return nullptr;
}
