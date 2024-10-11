#pragma once
#include "common.h"

struct HNode;

struct Page
{
	std::string mName;
	std::string mIcon;
	std::string mLayout;

	static void Static_Init();
	static void Static_Done();

	static Page* Static_Add(const HNode& pageNode);
	static const Page* Static_Find(const char* pageName);

	bool IsGutter() const
	{
		return mName == "_gutter";
	}

	bool UsesGutterLayout() const
	{
		return mLayout == "gutter";
	}

	static std::vector<Page*> gPages;
};
