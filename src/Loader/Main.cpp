#include "Loader/Main.h"
#include "Loader/Layout/Layout.h"
#include "Loader/Layout/Node/Container/LinearLayoutNode.h"
#include "Loader/Yaml.h"
#include "Device/Derived/Sources/Script/Script.h"
#include "Device/Refresh.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Modules/Module.h"
#include "Util/Config/ConfigFile.h"

//#define DEBUG_ASSERT_ON_MISSING_DEVICE_FACTORY
#define USE_SCRIPTS // use builtin hue when disabled

std::vector<Source*> gSources;
std::vector<std::string> gBasicSourceNames;

void AddModules(const ModulesReader& config, TransientConfig& transientConfig, const SecretsReader& secretsConfig, RefreshHandler& refreshHandler)
{
	ModuleRegistry::Static_Init();

	// ini based setup (any modules from cpp files we link against, will have registered themselves via statics)
	std::vector<std::string> moduleNames;
	config.PopulateModules(moduleNames);

	const std::vector<ConfigFileSection>& moduleSections = config.GetSections();

	for(const std::string& stlModuleName : moduleNames)
	{
		const char* moduleName = stlModuleName.c_str();

		const ModuleSection* moduleSection = &gEmptySection;
		for(const ModuleSection& section : config.GetSections())
			if (section.m_name == stlModuleName)
				moduleSection = &section;

		Module::InitParams initParams(*moduleSection, transientConfig, secretsConfig, refreshHandler, stlModuleName);
		Module* module = ModuleRegistry::Static_Create(moduleName, initParams);
		if (!module)
		{
			printf("%s: failed to create module\n", moduleName);
			assert(false);
		}
	}
}

void AddSource(Source* newSource)
{
	const char* newSourceName = newSource->GetName();
	for(Source* oldSource : gSources)
		if (!strcmp(oldSource->GetName(), newSourceName))
		{
			printf("%s: error, multiple Sources resolve to this name\n", newSourceName);
			assert(false);
			return;
		}

	// caveat street:
	// - without adding any interface on the factory, 
	//   the simplest way to detect 'BasicDevice' is to create one
	// - as my clunky rtti only has GetType() and can't detect inheritance,
	//   the simplest route to that is just checking it contains
	//   the reflection data BasicDevice requires
#if 0 // MediaVolumeSource should mean we don't need this hack	
	if (!strcmp(newSource->GetName(), "mpdvolume"))
	{
		// MediaVolumeDeviceUI has custom code
		// BasicDeviceUILayoutNode *replaces* DeviceUIs (on the grounds they are all the same)
		// so we can't use it
	}
	else
#endif	
	if (Device* dummy = newSource->CreateDevice())
	{
		const Reflectable::Data& reflectionData = dummy->GetReflectionData();
		if (reflectionData.Find("enabled", false) && 
			reflectionData.Find("value",   false))
		{
			gBasicSourceNames.push_back(newSourceName);
		}

		delete dummy;
	}

	gSources.push_back(newSource);
}

void AddSources(const SecretsReader& secretsConfig, const ModulesReader& modulesConfig)
{
	// we only want one of each of these
	// also note that they have a section pointer passed to them
	//AddSource(new NestSource(secretsConfig));
	
	#ifdef USE_SCRIPTS
	// yet anything with [script] should make a new source
	// since we can iterate matching sections, we can also pass the section pointer to each instance
	for(const ConfigFileSection& moduleSection : modulesConfig.GetSections())
	{
		// dup from Reader::CreateDevicesFromConfig()
        size_t delimitIndex = moduleSection.m_name.find_last_of(':');
        std::string sectionName = moduleSection.m_name.substr(0, delimitIndex);

		if (sectionName == "script")
		{
			AddSource(ScriptSource::Create(secretsConfig, moduleSection));
		}
	}
	#endif

	// add module sources via another vector, so we can still validate them
	{
		std::vector<Source*> moduleSources;

		ModuleRegistry::Static_AddSources(secretsConfig, moduleSources);

		for(Source* source : moduleSources)
			AddSource(source);
	}
}

bool IsBasicSourceName(const char* sourceName)
{
	for(const std::string& basicSourceName : gBasicSourceNames)
		if (basicSourceName == sourceName)
			return true;

	return false;
}

void FreeSources()
{
	for(Source* source : gSources)
		delete source;
	gSources.clear();
}

void PruneLayout(HNode* node)
{
	std::vector<HNode*>::iterator childIter = node->mChildren.begin();
	while(childIter != node->mChildren.end())
	{
		HNode* child = *childIter;
		bool removeChild = false;

		if (const char* moduleName = child->GetValue(".ifModule"))
		{
			if (!ModuleRegistry::Static_IsModuleCreated(moduleName))
				removeChild = true;
		}
		
		if (const char* define = child->GetValue(".ifDef"))
		{
			// ifdefs we care about will have to be manually handled here.
			// this logic mainly exists as webkit abstraction/registration is currently clumsy.
			if (!strcmp(define, "USE_WEBKIT"))
			{
				#ifdef USE_WEBKIT
				#else
				removeChild = true;
				#endif
			}
			else
				assertm(false, "%s: not a recognised define\n", define);
		}
		
		if (const char* flag = child->GetValue(".if"))
		{
			if (!strcasecmp(flag, "true"))
				;
			else
				removeChild = true;
		}

		if (removeChild)
		{
			childIter = node->mChildren.erase(childIter);
			delete child;
		}
		else
		{
			PruneLayout(child);
			++childIter;
		}
	}
}

void CreateDevicesAndUI(const char* DataPath, RefreshHandler& refresh)
{
	const HNode* rootNode = LoadAllLayout(DataPath);
	assertm(rootNode, "no root node. missing layout yaml?\n"); // see build.sh

	PruneLayout((HNode*)rootNode);

	LayoutNodeInitData init(refresh);

	#if 0
	LayoutNode* lNode = new LayoutNode(nullptr, init);
	#else
	// we can't create an abstract LayoutNode any more, and tbh it was always a bit weird anyway
	// so let's try creating a LinearLayoutNode, which feels more expected
	HNode dummy;
	dummy.mName = "root";
	dummy.AddKeyValue("orient", "vertical");
	dummy.AddKeyValue("spacing", "3");
	//dummy.AddKeyValue("fill", "0");
	LinearLayoutNode* lNode = new LinearLayoutNode();
	bool ok = lNode->Load(&dummy, init);
	assert(ok);
	#endif

	Layout_Init(rootNode, lNode, init);

	// probably should be a better way to manage this
	// we can't kill it when the loader goes out of scope
	delete rootNode;
}

// probably replacement for CreateDevice() below, though tbh is a bit of a messy clone
Device* CreateRefreshableDevice(Refreshable* refreshable, const std::string& factoryName, const HNode* deviceNode, RefreshHandler& refresh, const float forcedUpdateFrequency)
{
	// unfortunate, but we need it for now: the Source doesn't start with a refresh rate, 
	// it just gets one as a result of being assigned a Worker via SetWorker()
	float updateFrequency = forcedUpdateFrequency ? forcedUpdateFrequency : RefreshHandler::DefaultUpdateFrequency;
	if (const char* value = deviceNode->GetValue("frequency"))
	{
		updateFrequency = atof(value);
		assert(updateFrequency > 0.0f);
	}

	// we definitely need to search gSources[]
	for(Source* source : gSources)
		if (source->GetName() == factoryName)
		{
			if (Device* device = source->CreateDeviceFromHNode(*deviceNode))
			{
				// we need to register with something very similar to Refresh.AddSourceDevice(),
				// but we need to get our Refreshable pointer in, so it can call us back
				refresh.AddDeviceRefreshable(refreshable, updateFrequency, source, device);

				return device;
			}
		}

	// leaving this logging here, from original CreateDevice().
	// in current testing it fails creating the node (ie. before we even get here), but if we do fail here it could be significant
	#ifdef DEBUG_ASSERT_ON_MISSING_DEVICE_FACTORY
	assertm(bHandled, "%s: failed to find a matching DeviceFactory\n", factoryName.c_str());
	#else
	printf("%s: failed to find a matching DeviceFactory\n", factoryName.c_str()); // we _might_ have found a matching source
	#endif

	return nullptr;
}

void Main_UIInit(UIMain* uiMain)
{
	Layout_UIInit(uiMain);
}

UIControl* Main_Populate(UIMain* uiMain)
{
	return Layout_Populate(uiMain);
}

LayoutNode* Main_Search(const std::string& alias)
{
	return Layout_Search(alias);
}

void Main_Tick()
{
	Layout_Tick();
}

void Main_FreeLayout()
{
	Layout_Free();
}

void ListDevicesFromPopulate()
{
	DeviceMessageWorkerData workerData;

	for(Source* source : gSources)
	{
		std::vector<Device*> devices;
		source->Worker_Populate(workerData, devices);

		for(Device* device : devices)
		{
			device->LogDescription();

			delete device;
		}
	}

	FreeSources(); // could use the one in main() if caller didn't return
	return;
}
