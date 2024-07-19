#include "Util/Config/ModulesReader.h"
#include "Util/Config/ConfigFile.h"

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
	if (const ConfigFileSection* moduleSection = mConfig->GetSection("modules"))
	{
		for(const ConfigFileKeyValue& keyValue : moduleSection->m_keys)
		{
            outModules.push_back(keyValue.m_key);
		}
	}
}

const std::vector<ConfigFileSection>& ModulesReader::GetSections() const
{
    return mConfig->GetSections();
}
