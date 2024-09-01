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
    const char* value = section.GetValue(key);
    if (!value)
    {
        printf("%s: failed to find key in section:%s of ini:%s\n", key, sectionName, mConfig->GetFilename().c_str());
        exit(1); // behaviour per GetMandatorySection();
    }
    return value;
}
