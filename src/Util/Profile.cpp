#include "Util/Profile.h"
#include <gtk/gtk.h> // bad, but at least it's contained to the cpp

ProfileBlock::ProfileBlock(const char* name, const int flags)
	: mName(name)
	, mFlags(flags)
	, mStartUS(g_get_monotonic_time())
{
}

ProfileBlock::~ProfileBlock()
{
	if ((mFlags & Flag_Mute) == 0)
	{
		gint64 endUS = g_get_monotonic_time();
		gint64 deltaUS = endUS - mStartUS;

		float deltaMS = (float)deltaUS / 1000.0f;
		float deltaS = deltaMS / 1000.0f;

		printf("%s: %.02fms%s", mName, deltaMS, (mFlags & Flag_NoLineBreak) ? " | " : "\n");
	}
}
