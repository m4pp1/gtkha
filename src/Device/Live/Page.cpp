#include "Device/Live/Page.h"
#include "Util/Config/HNode.h"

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

Page* Page::Static_Add(const HNode& pageNode)
{
	Page* page = nullptr;

	const std::string& pageName = pageNode.mName;
	if (pageName.length())
	{
		page = new Page;
		page->mName = pageName;

		if (const char* value = pageNode.GetValue("icon")) // run: gtk3-icon-browser
			page->mIcon = value; // gutter won't have an icon, but probably everything else should

		if (const char* layout = pageNode.GetValue("layout"))
			if (PageLayoutFromString(layout, page->mLayout))
				;
			else
				assertm("%s: invalid page layout", layout);

		if (pageName == "_gutter")
		{
			assert(page->mLayout == EPageLayout::Linear); // by convention gutter layout is linear (it doesn't really matter though)
			page->mLocation = EPageLocation::Gutter;
		}
		else
		{
			page->mLocation = EPageLocation::Stack;
		}

		gPages.push_back(page);
	}
	else
	{
		printf("page section declared without a name\n");
		assert(false);
	}

	return page;
}

const Page* Page::Static_Find(const char* pageName)
{
	for(const Page* page : gPages)
		if (page->mName == pageName)
			return page;

	return nullptr;
}

bool PageLayoutFromString(const char* text, EPageLayout& outPageLayout)
{
	if (!strcmp(text, "linear"))
		outPageLayout = EPageLayout::Linear;
	else if (!strcmp(text, "grid"))
		outPageLayout = EPageLayout::Grid;
	else
		return false;

	return true;
}
