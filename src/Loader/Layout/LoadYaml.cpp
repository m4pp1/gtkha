#include "Loader/Layout/LoadYaml.h"
#include "Util/Config/NYaml.h"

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

const HNode* LoadAllLayout(const char* DataPath)
{
	std::string layoutFileName = std::string(DataPath) + "/" + "layout.yaml";
	const HNode* rootNode = LoadLayout(layoutFileName.c_str());

	return rootNode;
}
