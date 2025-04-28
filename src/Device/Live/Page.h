#pragma once
#include "common.h"

struct HNode;

enum class EPageLocation
{
	Stack,
	Gutter,
};

enum class EPageLayout
{
	Linear,
	Grid,
};

bool PageLayoutFromString(const char* text, EPageLayout& outPageLayout);

class Layout;

struct Page
{
	std::string mName;
	std::string mIcon;
	EPageLocation mLocation;
	Layout* mLayout = nullptr; // TODO: something needs to delete this, complicated by the fact our dtor doesn't know its type

	static void Static_Init();
	static void Static_Done();

	static Page* Static_Add(const HNode& pageNode);
	static const Page* Static_Find(const char* pageName);

	static std::vector<Page*> gPages;
};
