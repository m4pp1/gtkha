#pragma once

#include "common.h"

// - reduce depdendencies on .ini based ConfigFile.h
//   most things which need to read have quite limited requirements
// - there isn't really any reason for this to be pure virtual long-term
//   (though it isn't performance critical)
//   it just avoids us including ConfigFile.h here
class ConfigLoader
{
public:
	ConfigLoader() {}
	virtual ~ConfigLoader() {}

	// get something which can identify where a loader error occurred
	// for .ini files, this will be the section
	virtual const char* GetID() const = 0;

	virtual const char* GetValue(const char* key) const = 0;
    virtual void GetBool(const char* key, bool& flag) const = 0;
};
