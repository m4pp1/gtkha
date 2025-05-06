#pragma once
#include "common.h"

struct HNode;

enum class EPageLocation
{
	Stack,
	Gutter,
};

struct LayoutNode;

struct Page
{
	std::string mName;
	std::string mIcon;
	EPageLocation mLocation;
	const LayoutNode* mLayout = nullptr;

	static void Static_Init();
	static void Static_Done();

	static Page* Static_Add(const HNode& pageNode);
	static const Page* Static_Find(const char* pageName);

	static std::vector<Page*> gPages;
};
