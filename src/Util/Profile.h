#pragma once

struct ProfileBlock
{
	ProfileBlock(const char* name, bool endLine = true);
	~ProfileBlock();

	const char* mName; // note: on attempt is made to strdup() this, don't use dynamic strings
	const bool mEndLine;
	long mStartUS; // gint64 is "signed long"
};
