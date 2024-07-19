#include "Util/Config/SecretsReader.h"
#include "Util/Config/ConfigFile.h"

SecretsReader::SecretsReader(const char* filename)
{
    mConfig = new ConfigFile(filename);
}

SecretsReader::~SecretsReader()
{
    delete mConfig;
}

const char* SecretsReader::GetValue(const char* sectionName, const char* key) const
{
    const ConfigFileSection& section = mConfig->GetMandatorySection(sectionName);
    return section.GetValue(key);
}
