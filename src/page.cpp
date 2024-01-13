#include "page.h"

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
