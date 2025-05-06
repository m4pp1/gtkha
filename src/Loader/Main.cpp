#include "Loader/Main.h"
#include "Loader/Layout.h"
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
#include "Device/Live/Page.h"
#include "Modules/Module.h"
#include "Util/Config/ConfigFile.h"
#include <gtk/gtk.h>

//#define DEBUG_ASSERT_ON_MISSING_DEVICE_FACTORY
#define USE_SCRIPTS // use builtin hue when disabled

std::vector<Source*> gSources;
std::vector<Reader*> gReaders;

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

	gSources.push_back(newSource);
}

void AddSources(const SecretsReader& secretsConfig, const ModulesReader& modulesConfig)
{
	Page::Static_Init();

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

void FreeSources()
{
	for(Source* source : gSources)
		delete source;
	gSources.clear();

	for(Reader* reader : gReaders)
		delete reader;
	gReaders.clear();	
}

void FreePages()
{
	// free things Page doesn't know how to
	for(Page* page : Page::gPages)
	{
		delete page->mLayout;
		page->mLayout = nullptr;
	}
}

void CreateDevicesAndUI(const char* DataPath, RefreshHandler& refresh)
{
	const HNode* rootNode = LoadAllLayout(DataPath);

#if 1
	LayoutNode* lNode = new LayoutNode(nullptr);
	lNode->mName = "root";

	InitData init(refresh);
	LayoutLoad_Root(rootNode, lNode, init);
	Layout_CreatePages();
#else	
	// Load Devices from .page files (for Sources, the actual data will be filed in later)
	for(const HNode* pageNode : rootNode->mChildren)
	{
		Page* page = Page::Static_Add(*pageNode);
		assert(page);

		#if 0 // this data is now private, i'm not convinced it's worth keeping the functionality
		EPageLayout pageLayout;
		bool valid = PageLayoutFromNode(pageNode, pageLayout);
		assert(valid);
		if (page->mLocation == EPageLocation::Gutter)
			assert(pageLayout == EPageLayout::Linear); // by convention gutter layout is linear (it doesn't really matter though);
		#endif

		GtkOrientation orientation = (page->mLocation == EPageLocation::Gutter) ? GTK_ORIENTATION_HORIZONTAL : GTK_ORIENTATION_VERTICAL; // TODO: horrible hack
		Layout* layout = Layout::CreateLayoutFromNode(pageNode, orientation);
		assert(layout);
		page->mLayout = layout;
		layout->CreateDevices(pageNode, refresh);
	}
#endif

	// probably should be a better way to manage this
	// we can't kill it when the loader goes out of scope
	delete rootNode;
}

Device* CreateDevice(const HNode* deviceNode, RefreshHandler& refresh)
{
	float updateFrequency = RefreshHandler::DefaultUpdateFrequency;
	if (const char* value = deviceNode->GetValue("frequency"))
	{
		updateFrequency = atof(value);
		assert(updateFrequency > 0.0f);
	}

	const std::string& sectionName = deviceNode->mName;
	bool bHandled = false;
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
