#pragma once
#include "common.h"

struct ScreenSaver
{
	static bool Static_IsActive(unsigned long& idle);
	static void Static_Activate();
};
