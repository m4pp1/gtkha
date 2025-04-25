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

inline void ConfigFatal(const char* fmt, ...)
{
    constexpr size_t BufferSize = 1000;
    char buffer[BufferSize];

	va_list va;
	va_start(va, fmt);
	vsnprintf(buffer, BufferSize, fmt, va);
	va_end(va);

	printf("%s\n", buffer);
	exit(1);
}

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

	void Load(const char* filename)
	{
		if (FILE* fin = fopen(filename, "rt"))
		{
			while (!feof(fin))
			{
				char line[512];
				if (fgets(line, sizeof(line), fin) && strlen(line) && SanitiseLine(line))
				{
					if (line[0] == '[')
						AddSection(line);
					else
						AddKeyValue(line);
				}
			}

			fclose(fin);
		}

		m_filename = filename;
	}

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
	bool SanitiseLine(char* line)
	{
#if 0 // on linux, opening "rt" on a crlf text file still gets both characters
		line[strlen(line) - 1] = 0;
#else
		for (size_t end = strlen(line); end > 0 && strchr("\r\n", line[end - 1]); --end)
			line[end - 1] = 0;
#endif

		if (char* comment = strchr(line, '#'))
			*comment = 0;

		for (size_t end = strlen(line); end > 0 && line[end - 1] == ' '; --end)
			line[end - 1] = 0;

		return strlen(line);
	}

	void AddSection(char* line)
	{
		char* close = strrchr(line, ']');
		if (close)
		{
			*close = 0;
			const char* name = &line[1];

			ConfigFileSection section;
			section.m_name = name;
			m_sections.push_back(section);
		}
		else
		{
			assert(false);
		}
	}

	void AddKeyValue(char* line)
	{
		char* equals = strchr(line, '=');

		char* key = line;
		char* value = equals + 1;
		*equals = 0;

		// remove trailing whitespace
		while(strlen(key) && key[strlen(key)-1] == ' ')
			key[strlen(key)-1] = 0;
		assert(strlen(key));

		// remove leading whitespace
		while(*value == ' ')
			value++;

		if (m_sections.size())
		{
			ConfigFileSection& section = m_sections.back();

			ConfigFileKeyValue keyValue;
			keyValue.m_key = key;
			keyValue.m_value = value;
			section.m_keys.push_back(keyValue);
		}
		else
			assert(false);
	}

	std::string m_filename;
	std::vector<ConfigFileSection> m_sections;
};
