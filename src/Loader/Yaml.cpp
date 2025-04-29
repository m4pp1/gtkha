#include "Loader/Yaml.h"
#include "Util/Config/NYaml.h"

#define USE_YAML_LOADER // else: use ini layoutloaders

#ifdef USE_YAML_CPP
#include <yaml-cpp/yaml.h>
void YamlNode(const YAML::Node& yamlNodeIn, HNode* hNodeOut, int indent)
{
	for(YAML::const_iterator it = yamlNodeIn.begin(); it != yamlNodeIn.end(); ++it) // is modern iteration possible instead?
	{
		const std::string key = it->first.as<std::string>();

		for(int i = 0; i < indent; ++i)
			printf("  ");

		YAML::NodeType::value type = it->second.Type();
		if (type == YAML::NodeType::Scalar)
		{
			const std::string& valueAsString = it->second.as<std::string>();
			printf("%s: %s\n", key.c_str(), valueAsString.c_str());

			hNodeOut->AddKeyValue(key.c_str(), valueAsString.c_str());
		}
		else
		{
			printf("%s\n", key.c_str());

			const YAML::Node& valueAsNode = it->second.as<YAML::Node>();
			if (!valueAsNode.IsNull())
			{
				HNode* hChildOut = new HNode;
				hChildOut->mName = key;
				hNodeOut->AddChild(hChildOut);

				YamlNode(valueAsNode, hChildOut, indent + 1);
			}
		}
	}
}

const HNode* LoadLayout(const char* yamlFilename)
{
	YAML::Node config = YAML::LoadFile(yamlFilename); // i think this throw()s on error or something mad
	HNode* root = new HNode;

	YamlNode(config, root, 0);
	return root;
}
#else // dependency free yaml loader
const HNode* LoadLayout(const char* yamlFilename)
{
	return LoadNYaml(yamlFilename);
}
#endif

//
//
//

#ifdef USE_YAML_LOADER
// see above
#else
HNode* LoadPages(const char* dir)
{
	HNode* root = new HNode;

	// Gather .page files
	std::vector<std::string> pageFiles;
	if (chdir(DataPath) == 0)
	{
		DirIter dirIter;
		DirIter::File file;
		while(dirIter.Next(file))
		{
			const char* ext = strrchr(file.m_name.c_str(), '.');

			if (file.m_isDir == false && ext && !strcmp(ext, ".page"))
				pageFiles.push_back(std::string(DataPath) + "/" + file.m_name);
		}

		chdir("..");
	}
	std::sort(pageFiles.begin(), pageFiles.end());

	// Parse .page files
	for(std::string& filename : pageFiles)
	{
		ConfigFile config(filename.c_str());
		HNode* pageNode = new HNode;

		// Parse [page] section
		if (const ConfigFileSection* pageSection = config.GetSection("page"))
		{
			for(const ConfigFileKeyValue& keyValue : pageSection->m_keys)
			{
				if (keyValue.m_key == "name")
					pageNode->mName = keyValue.m_value;
				else
					pageNode->AddKeyValue(keyValue.m_key.c_str(), keyValue.m_value.c_str());
			}
		}
		else
		{
			printf("%s: page file missing [page]\n", filename.c_str());
			continue;
		}

		// Parse other sections
		for(const ConfigFileSection& section : config.GetSections())
		{
			if (section.m_name == "page")
				continue;

			// unpack section name
			const std::string& sectionName = section.m_name;
			size_t delimitIndex = sectionName.find_last_of(':');
			std::string deviceName = sectionName.substr(0, delimitIndex);
			const char* columnName = "0";
			if (delimitIndex != std::string::npos)
				columnName = sectionName.c_str() + delimitIndex + 1;

			// find/add column
			HNode* columnNode = nullptr;

			for(HNode* oldColumnNode : pageNode->mChildren)
				if (oldColumnNode->mName == columnName)
					columnNode = oldColumnNode;

			if (!columnNode)
			{
				columnNode = new HNode;
				columnNode->mName = columnName;
				pageNode->AddChild(columnNode);
			}

			// create device
			HNode* deviceNode = new HNode;
			deviceNode->mName = deviceName;

			// create device keys
			for(const ConfigFileKeyValue& keyValue : section.m_keys)
				deviceNode->AddKeyValue(keyValue.m_key.c_str(), keyValue.m_value.c_str());

			columnNode->AddChild(deviceNode);
		}

		root->AddChild(pageNode);
	}

	return root;
}
#endif

const HNode* LoadAllLayout(const char* DataPath)
{
#ifdef USE_YAML_LOADER
	std::string layoutFileName = std::string(DataPath) + "/" + "layout.yaml";
	const HNode* rootNode = LoadLayout(layoutFileName.c_str());
#else
	const HNode* rootNode = LoadPages(DataPath);
#endif

	return rootNode;
}
