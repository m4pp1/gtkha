#pragma once
#include "common.h"

class  ConfigFile;
struct ConfigFileSection;

typedef ConfigFileSection ModuleSection;
extern ModuleSection gEmptySection;

class ModulesReader
{
public:
	ModulesReader(const char* filename);
	~ModulesReader();

	void PopulateModules(std::vector<std::string>& outModules) const;
	const std::vector<ConfigFileSection>& GetSections() const;
	const ConfigFileSection* GetSection(const char* name) const;

private:
	ConfigFile* mConfig;
};
