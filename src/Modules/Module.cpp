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
		// maybe we come to adding automatic module order loading, either 
		// - figure out the loading order initially by describing module dependencies as part of the module
		// - allow modules to create their dependencies on-demand as they look them up
		// maybe the teardown mechanism differs then, but we do basically need to teardown in reverse setup order
		std::vector<Module*>& constructionOrderedModules = gThis->mConstructionOrder; 
		for(std::vector<Module*>::reverse_iterator iter = constructionOrderedModules.rbegin(); iter != constructionOrderedModules.rend(); ++iter)
			delete *iter;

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