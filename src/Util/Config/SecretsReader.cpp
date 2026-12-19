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

bool SecretsReader::SectionExists(const char* sectionName) const
{
	return mConfig->GetSection(sectionName) != nullptr;
}


const char* SecretsReader::GetValue(const char* sectionName, const char* key) const
{
	const ConfigFileSection& section = mConfig->GetMandatorySection(sectionName);
	const char* value = section.GetValue(key);
	if (!value)
		ConfigFatal("failed to find key:%s in section:%s of ini:%s\n", key, sectionName, mConfig->GetFilename().c_str());
	return value;
}
