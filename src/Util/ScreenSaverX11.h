#pragma once
#include "common.h"

struct X11
{
	static void Static_Init();
	static void Static_Done();

    static bool Static_IsActive(unsigned long& idle);
    static void Static_Activate();
};
