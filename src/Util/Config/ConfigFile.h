#pragma once

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <string>
#include <vector>
#include <stdarg.h>

struct ConfigFileKeyValue
{
	std::string m_key;
	std::string m_value;
};

void ConfigFatal(const char* fmt, ...);

struct ConfigFileSection
{
	const char* GetValue(const char* key) const
	{
		for (const ConfigFileKeyValue& pair : m_keys)
			if (pair.m_key == key)
				return pair.m_value.c_str();
		return nullptr;
	}

	void GetBool(const char* key, bool& flag) const
	{
		const char* value = GetValue(key);
		if (value)
			flag = atoi(value);
	}

	const char* GetMandatoryValue(const char* key) const
	{
		if (const char* value = GetValue(key))
			return value;

		// yes, i know it doesn't show the ini filename :(
		ConfigFatal("failed to find key \'%s\' in section \'%s\'\n", key, m_name.c_str());

		return nullptr;
	}

	void GetMandatoryBool(const char* key, bool& flag) const
	{
		const char* value = GetMandatoryValue(key);
		flag = atoi(value);
	}

	std::string m_name;
	std::vector<ConfigFileKeyValue> m_keys;
};

class ConfigFile
{
public:
	ConfigFile() 
	{
	}

	ConfigFile(const char* filename)
		: ConfigFile()
	{
		Load(filename);
	}

	void Load(const char* filename);

	const std::string& GetFilename() const { return m_filename; }

	const std::vector<ConfigFileSection>& GetSections() const { return m_sections; }
	const ConfigFileSection* GetSection(const char* reqSection) const
	{
		for (const ConfigFileSection& section : m_sections)
		{
			if (section.m_name == reqSection)
			{
				return &section;
			}
		}

		return nullptr;
	}

	const ConfigFileSection& GetMandatorySection(const char* name) const
	{
		const ConfigFileSection* section = GetSection(name);
		if (section == nullptr)
		{
			printf("%s: failed to find section (filename:%s)\n", name, m_filename.c_str());
			exit(1);
		}
		return *section;
	}

private:
	bool SanitiseLine(char* line) const;
	void AddSection(char* line);
	void AddKeyValue(char* line);

	std::string m_filename;
	std::vector<ConfigFileSection> m_sections;
};
