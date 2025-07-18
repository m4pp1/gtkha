#pragma once

struct ProfileBlock
{
	ProfileBlock(const char* name);
	~ProfileBlock();

	const char* mName; // note: on attempt is made to strdup() this, don't use dynamic strings
	long mStartUS; // gint64 is "signed long"
};
