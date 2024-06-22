#pragma once
#include "common.h"

typedef struct _GtkWindow GtkWindow;

struct ScreenSaver
{
	static void Static_Init(GtkWindow* window);
	static void Static_Done();
	
	static bool Static_IsActive(unsigned long& idle);
	static void Static_Activate();
};
