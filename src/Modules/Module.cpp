#include "Modules/Module.h"
#include "Util/Config/ConfigFile.h"

ModuleRegistry* ModuleRegistry::gThis = nullptr;

//
//
//

ModuleFactory::ModuleFactory(const char* name)
{
	ModuleRegistry::Static_Init();
	ModuleRegistry::Static_Register(name, this);
}

//
//
//

void ModuleRegistry::Static_Init()
{
	if (gThis == nullptr)
		gThis = new ModuleRegistry;
}

void ModuleRegistry::Static_Done()
{
	if (gThis)
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			delete pair.second;

		gThis->mModules.clear();

		delete gThis;
		gThis = nullptr;
	}
}

//
// main bootstrap
//

void Modules_Init(const ModulesReader& config, TransientConfig& transientConfig, const SecretsReader& secretsConfig, RefreshHandler& refreshHandler)
{
	ModuleRegistry::Static_Init();

	// ini based setup (any modules from cpp files we link against, will have registered themselves via statics)
	std::vector<std::string> moduleNames;
	config.PopulateModules(moduleNames);

	const std::vector<ConfigFileSection>& moduleSections = config.GetSections();

	for(const std::string& stlModuleName : moduleNames)
	{
		const char* moduleName = stlModuleName.c_str();

		ModuleSection emptySection;
		emptySection.m_name = moduleName;
		const ModuleSection* moduleSection = &emptySection;

		for(const ModuleSection& section : config.GetSections())
			if (section.m_name == stlModuleName)
				moduleSection = &section;

		Module::InitParams initParams(config, *moduleSection, transientConfig, secretsConfig, refreshHandler, stlModuleName);
		Module* module = ModuleRegistry::Static_Create(moduleName, initParams);
		if (!module)
		{
			printf("%s: failed to create module\n", moduleName);
			assert(false);
		}
	}
}