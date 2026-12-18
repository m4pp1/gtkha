#include "Util/Config/ConfigFile.h"
#include <unistd.h>

char gHostName[64] = { 0 };

void ConfigInit()
{
	int err = gethostname(gHostName, sizeof(gHostName) - 1);
	if (err)
		perror("ConfigInit: gethostname() failed - ");
}

void ConfigFatal(const char* fmt, ...)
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

// this is the base implementation, we'll make it internal use only
static const char* GetValueFromPairs(const std::vector<ConfigFileKeyValue>& pairs, const char* key)
{
	for (const ConfigFileKeyValue& pair : pairs)
		if (pair.m_key == key)
			return pair.m_value.c_str();
	return nullptr;
}

// public implementation used by all other methods
const char* ConfigFileSection::GetValue(const char* key) const
{
	// first check for keys specific to this machine
	// if this proves hot during load we can use a fixed buffer we write to the end of, skipping the stl
	if (gHostName[0])
	{
		std::string keyWithMachineName = key;
		keyWithMachineName.append("?");
		keyWithMachineName.append(gHostName);

		if (const char* value = GetValueFromPairs(m_keys, keyWithMachineName.c_str()))
			return value;
	}

	// general check
	return GetValueFromPairs(m_keys, key);
}

void ConfigFile::Load(const char* filename)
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

bool ConfigFile::SanitiseLine(char* line) const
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

void ConfigFile::AddSection(char* line)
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

void ConfigFile::AddKeyValue(char* line)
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
