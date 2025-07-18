#pragma once

struct ProfileBlock
{
	// these are (weirdly?) 'negative' flags, since we'd like flags to default to 0 and it feels like composition is simpler this way
	static constexpr int Flag_Mute         = 0x01;
	static constexpr int Flag_NoLineBreak  = 0x02;

	ProfileBlock(const char* name, const int flags = 0);
	~ProfileBlock();

	const char* mName; // note: on attempt is made to strdup() this, don't use dynamic strings
	const int mFlags;
	long mStartUS; // gint64 is "signed long"
};
