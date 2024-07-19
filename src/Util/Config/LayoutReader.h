#pragma once
#include "common.h"

struct ConfigFileSection;

// under the hood, this is an ini loader
// - it needn't stay that way (yaml?)
// - it would be nice if other things aren't tied to this changing from ini
class LayoutReader
{
public:
	LayoutReader(const ConfigFileSection* section)
		: mSection(section)
	{
	}

	// get something which can identify where a loader error occurred
	// for .ini files, this will be the section
	const char* GetID() const;

	const char* GetValue(const char* key) const;
    void GetBool(const char* key, bool& flag) const;

private:
	const ConfigFileSection* mSection;
};
