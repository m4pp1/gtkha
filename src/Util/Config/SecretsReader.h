#pragma once

class ConfigFile;

// - because we don't know the Source name until the Source has been created
//   we need a slightly different interface from LayoutReader (now deceased, so: ConfigFile::Section)
// - we'll also fatal on errors, as that's what we used to via GetMandatorySection()
// - having to pass the section in to each query, rather than having a section abstraction, for legacy reasons
class SecretsReader
{
public:
	SecretsReader(const char* filename);
	~SecretsReader();

	bool SectionExists(const char* sectionName) const;
	const char* GetValue(const char* sectionName, const char* key) const;

private:
	ConfigFile* mConfig;
};
