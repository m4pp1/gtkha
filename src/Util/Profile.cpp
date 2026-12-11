#include "Util/Profile.h"
#include <gtk/gtk.h> // bad, but at least it's contained to the cpp

ProfileBlock::ProfileBlock(const std::string& name, const int flags, ProfileBlock* parent)
	: mName(name)
	, mFlags(flags)
	, mParent(parent)
	, mStartUS(g_get_monotonic_time())
{
}

ProfileBlock::~ProfileBlock()
{
	// unless we have already been manually ended, do that now
	if ((mFlags & Flag_Ended) == 0)
		ManualEnd();
}

float ProfileBlock::ManualEnd()
{
	// only once
	assert((mFlags & Flag_Ended) == 0);
	mFlags |= Flag_Ended;

	// calculate regardless
	gint64 endUS = g_get_monotonic_time();
	gint64 deltaUS = endUS - mStartUS;

	float deltaMS = (float)deltaUS / 1000.0f;
	float deltaS = deltaMS / 1000.0f;

	if ((mFlags & Flag_Mute) == 0)
	{
		char buf[256];
		sprintf(buf, "%s: %.02fms%s", mName.c_str(), deltaMS, (mFlags & Flag_NoLineBreak) ? " | " : "\n");

		if (mParent && (mFlags & Flag_NoLineBreak))
			mParent->mChildText.append(buf);
		else
			printf("%s%s", mChildText.c_str(), buf);
	}

	return deltaS;
}

long GetMS()
{
	return g_get_monotonic_time() / 1000;
}
