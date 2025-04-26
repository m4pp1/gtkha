#pragma once
#include "common.h"

struct HNode;

enum class EPageLocation
{
	Stack,
	Gutter,
};

struct Page
{
	std::string mName;
	std::string mIcon;
	std::string mLayout;
	EPageLocation mLocation;

	static void Static_Init();
	static void Static_Done();

	static Page* Static_Add(const HNode& pageNode);
	static const Page* Static_Find(const char* pageName);

	bool UsesGutterLayout() const
	{
		return mLayout == "gutter";
	}

	static std::vector<Page*> gPages;
};
