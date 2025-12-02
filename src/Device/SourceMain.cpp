#include "Device/SourceMain.h"
#include "Device/Source/Script/Script.h"
#include "Device/Message/DeviceMessageWorkerData.h"
#include "Refresh/Refresh.h"
#include "Modules/Module.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Config/HNode.h"

//#define DEBUG_ASSERT_ON_MISSING_DEVICE_FACTORY
#define USE_SCRIPTS // use builtin hue when disabled

std::vector<Source*> gSources;
std::vector<std::string> gBasicSourceNames;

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
		const Reflectable::TypeInfo& reflectionData = dummy->GetReflectionData();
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
