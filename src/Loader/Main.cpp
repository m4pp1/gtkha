#include "Loader/Main.h"
#include "Loader/Layout/Layout.h"
#include "Loader/Layout/Node/Container/LinearLayoutNode.h"
#include "Loader/Yaml.h"
#include "Device/Derived/Sources/Nest/Nest.h"
#include "Device/Derived/Sources/Script/Script.h"
#include "Device/Derived/Readers/Toggles/Toggles.h"
#include "Device/Derived/Readers/Buttons/Buttons.h"
#include "Device/Derived/Readers/Selects/Selects.h"
#include "Device/Derived/Readers/Images/Images.h"
#include "Device/Derived/Readers/Sliders/Sliders.h"
#include "Device/Derived/Readers/Labels/Labels.h"
#include "Device/Derived/Readers/Separators/Separators.h"
#include "Device/Refresh.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Modules/Module.h"
#include "Util/Config/ConfigFile.h"

//#define DEBUG_ASSERT_ON_MISSING_DEVICE_FACTORY
#define USE_SCRIPTS // use builtin hue when disabled

std::vector<Source*> gSources;
std::vector<Reader*> gReaders;
std::vector<std::string> gBasicSourceNames;

void AddModules(const ModulesReader& config, TransientConfig& transientConfig)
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

		Module* module = ModuleRegistry::Static_Create(moduleName, *moduleSection, transientConfig);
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
	AddSource(new NestSource(secretsConfig));
	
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
			AddSource(new ScriptSource(secretsConfig, moduleSection));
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

	// reader classes will specify the section name themselves, as we know all instances are of the same type
	gReaders.push_back(new Toggles);
	gReaders.push_back(new Buttons);
	gReaders.push_back(new Selects);
	gReaders.push_back(new Images);
	gReaders.push_back(new Sliders);
	gReaders.push_back(new Labels);
	gReaders.push_back(new Separators);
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

	for(Reader* reader : gReaders)
		delete reader;
	gReaders.clear();	
}

void CreateDevicesAndUI(const char* DataPath, RefreshHandler& refresh)
{
	const HNode* rootNode = LoadAllLayout(DataPath);

	LayoutNode::InitData init(refresh);

	#if 0
	LayoutNode* lNode = new LayoutNode(nullptr, init);
	#else
	// we can't create an abstract LayoutNode any more, and tbh it was always a bit weird anyway
	// so let's try creating a LinearLayoutNode, which feels more expected
	HNode dummy;
	dummy.mName = "root";
	dummy.AddKeyValue("orient", "vertical");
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
bool CreateRefreshableDevice(Refreshable* refreshable, const std::string& factoryName, const HNode* deviceNode, RefreshHandler& refresh)
{
	// unfortunate, but we need it for now: the Source doesn't start with a refresh rate, 
	// it just gets one as a result of being assigned a Worker via SetWorker()
	float updateFrequency = RefreshHandler::DefaultUpdateFrequency;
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
				refreshable->mDevice = device;

				// we need to register with something very similar to Refresh.AddSourceDevice(),
				// but we need to get our Refreshable pointer in, so it can call us back
				refresh.AddRefreshable(refreshable, source, updateFrequency);

				return true;
			}
		}
	// note: we do not want to search Readers, as our caller is replacing their functionality
	// possibly we need an error here

	return false;
}

// legacy accessor
Device* CreateDevice(const HNode* deviceNode, RefreshHandler& refresh)
{
	float updateFrequency = RefreshHandler::DefaultUpdateFrequency;
	if (const char* value = deviceNode->GetValue("frequency"))
	{
		updateFrequency = atof(value);
		assert(updateFrequency > 0.0f);
	}

	const std::string& sectionName = deviceNode->mName;
	bool bHandled = false; // nothing sets this :P
	for(Source* source : gSources)
		if (!bHandled && source->GetName() == sectionName)
		{
			if (Device* device = source->CreateDeviceFromHNode(*deviceNode))
			{
				refresh.AddSourceDevice(device, source, updateFrequency);
				return device;
			}
		}
	for(Reader* reader : gReaders)
		if (!bHandled && reader->GetName() == sectionName)
			if (Device* device = reader->CreateDeviceFromHNode(*deviceNode))
			{
				refresh.AddReaderDevice(device, updateFrequency);
				return device;
			}

	#ifdef DEBUG_ASSERT_ON_MISSING_DEVICE_FACTORY
	assertm(bHandled, "%s: failed to find a matching DeviceFactory\n", sectionName.c_str());
	#else
	if (!bHandled)
		printf("%s: failed to find a matching DeviceFactory\n", sectionName.c_str()); // we _might_ have found a matching source
	#endif
	return nullptr;
}

UIControl* Main_Populate(UIMain* uiMain)
{
	return Layout_Populate(uiMain);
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
