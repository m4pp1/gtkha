#pragma once
#include "common.h"

struct ProfileBlock
{
	// these are (weirdly?) 'negative' flags, since we'd like flags to default to 0 and it feels like composition is simpler this way
	static constexpr int Flag_Mute         = 0x01;
	static constexpr int Flag_NoLineBreak  = 0x02;
	static constexpr int Flag_Ended        = 0x04; // internal use only

	ProfileBlock(const std::string& name, const int flags = 0, ProfileBlock* parent = nullptr);
	~ProfileBlock();

	float ManualEnd();

	std::string mName;
	int mFlags;
	ProfileBlock* mParent;

	long mStartUS; // gint64 is "signed long"

	std::string mChildText;
};

long GetMS();
