#include "Util/Config/ModulesReader.h"
#include "Util/Config/ConfigFile.h"
#include <algorithm>

ModuleSection gEmptySection;

ModulesReader::ModulesReader(const char* filename)
{
	mConfig = new ConfigFile(filename);
}

ModulesReader::~ModulesReader()
{
	delete mConfig;
}

void ModulesReader::PopulateModules(std::vector<std::string>& outModules) const
{
	auto UniqueAdd = [&outModules](std::string string)
	{
		if (std::find(outModules.begin(), outModules.end(), string) == outModules.end())
			outModules.push_back(string);
	};

	if (const ConfigFileSection* moduleSection = mConfig->GetSection("modules"))
	{
		for(const ConfigFileKeyValue& keyValue : moduleSection->m_keys)
		{
			// push values first, so we can use them as dependencies
			// ultimately we could literally store dependencies along with the keys
			std::string value = keyValue.m_value;
			char* buffer = (char*)value.c_str();
			const char* delimit = ",";
			char* state;
			for(char* token = strtok_r(buffer, delimit, &state); token; token = strtok_r(nullptr, delimit, &state))
				UniqueAdd(token);

			// now keys
			UniqueAdd(keyValue.m_key);
		}
	}
}

const std::vector<ConfigFileSection>& ModulesReader::GetSections() const
{
	return mConfig->GetSections();
}

const ConfigFileSection* ModulesReader::GetSection(const char* name) const
{
	return mConfig->GetSection(name);
}
