// gtkha (c) m4pp1@msn.com
// - for build dependencies see grep command in build.sh
// 
// gtk
// - https://docs.gtk.org/gtk3/getting_started.html
// - ToggleButton: https://python-gtk-3-tutorial.readthedocs.io/en/latest/button_widgets.html
//
// debugging, either
// - wsl
//   - install wsl2
//   - gwsl (from Store) will give you x. it also has pulseaudio integrated - sound works in some apps, but i can't get mpd to use it
//   - install vscode (from .deb file)
//   - to debug: install gdb from apt and ensure .vscode/settings.json exists to set the cwd
// - or define DISPLAY= and WAYLAND_DISPLAY= to match the envs from a shell on the device, per my .vscode/launch.json

#include "common.h"
#include <gtk/gtk.h>
#include <gdk/gdk.h> // for GTK_CHECK_CAST?
#include <sys/resource.h>
#include "Util/JsonBuf.h"
#include "Util/Curl.h"
#include "Util/Config/HNode.h"
#include "Util/Config/ModulesReader.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Config/TransientData.h"
#include "Util/Config/NYaml.h"
#include "Util/MJPEG.h"
#include "Util/atoi_safe.h"
#include "Util/DirIter.h"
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
#include "Device/Live/LiveDevice.h"
#include "Device/Live/Page.h"
#include "Property/PropertyBinding.h"
#ifdef USE_MPD
#include "Modules/Media/MediaModule.h"
#endif
#include "Modules/ScreenSaver/ScreenSaverModule.h"
#include "Message/MessageDebug.h"
#include "Message/MessageWorker.h"
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIMain.h"
#include "UnitTests.h"


#define DEBUG_MEMORY
//#define DEBUG_QUIT_FROM_TIMER
//#define DEBUG_NO_REFRESH
//#define DEBUG_NARROW_WINDOW
#define USE_SCRIPTS // use builtin hue when disabled
#define USE_YAML_LOADER // else: use ini layoutloaders

//#define DEBUG_ASSERT_ON_MISSING_DEVICE_FACTORY

//#define USE_UNIT_TESTS
//#define QUIT_AFTER_N_TICKS

const char* WindowTitle = "Another Home Assistant";
const char* DataPath = "data"; // note: at time of writing hue.py also needs this path to fetch secrets

TransientConfig gTransientConfig;
std::vector<Source*> gSources;
std::vector<Reader*> gReaders;
#ifdef USE_MPD
//MPDModule* gMPD = nullptr;
#endif
int gTimerHandle;
ScreenSaverModule* gScreenSaverModule = nullptr;

gboolean GtkTimerUpdate(gpointer data);
gboolean GtkKeyPressed(GtkWidget* self, GdkEventKey* event, gpointer user_data);

//
//
//

namespace InputEater
{
	// options
	// - idle approach uses g_idle_add() which runs when gtk is idle, but is called constantly 
	//   so requires some kind of sleep mechanism
	// - the alternative is to create a (second) timeout hook, which is called periodically
	//   and doesn't require the manual sleep (imo, preferable, but unstable - see below)
	// results
	// - in both cases gtk manages the calls cooperatively on a single thread, i can see from
	//   adding enter/leave logging that neither happen at the same time, but despite this
	//   something about calling gtk_widget_show/hide from the second timeout handler
	//   seems to often crash the window manager a few frames after
	// - see note in Tick(), though logging also confirmed SetBlanked() is called within Tick()
	// additional
	// - the wm crashes seem confined to wayfire, while labwc seems ok.
	//   note that wayfire was still doing some blanking, so it's possible that 
	//   using SwayIdleScreenSaverModule under that (and associated wlopm calls) is a bad idea
	// - for now, i'm going to enable Timeout by default (my favourite)
	//   and accept that wayfire might be unstable
	enum class ETickMethod
	{
		None,
		Idle,
		Timeout
	};

	constexpr ETickMethod TickMethod = ETickMethod::Timeout;
	constexpr guint TimeoutMS = 100;

	GtkWidget* mWindow;
	int mTimerHandle;
	gboolean Tick(gpointer data);

	void Init(GtkWidget* hideWindow, int width, int height, bool fullscreen)
	{
		// - using GTK_WINDOW_TOPLEVEL gives reliable sizing, but we get window animation
		//   GTK_WINDOW_POPUP doesn't have animation, but needs some quirky setup
		// - using THREADED_SERVER in SwayIdleScreenSaverModule makes it more responsive, 
		//   but because our callback isn't triggered from the main thread, 
		//   calling gtk functions can break g_aplication_run()
		mWindow = hideWindow;

		bool useHighFrequency = false;
		switch(TickMethod)
		{
			case ETickMethod::None:
				// relies on ScreenSaverModule::Tick() calling Server::Tick()
				// other methods rely on either of these hooks triggering HighFrequencyTick()
				break;
			case ETickMethod::Idle:
				mTimerHandle = g_idle_add(Tick, nullptr);
				useHighFrequency = true;
				break;
			case ETickMethod::Timeout:
				mTimerHandle = g_timeout_add(TimeoutMS, Tick, nullptr);
				useHighFrequency = true;
				break;
		}
		if (gScreenSaverModule && useHighFrequency)
			gScreenSaverModule->SetTickServerInHighFrequencyTick(true);
	}

	void Done()
	{
		mTimerHandle = 0;
	}

	gboolean Tick(gpointer data)
	{
		if (!mTimerHandle)
			return false;
	
		// this can call trigger the callback registered by SetOnScreenSaverBlankedState(), which is our SetBlanked() method.
		// since this Tick() is called by gtk, the gtk calls done there are threadsafe
		// (admittedly, this is a fairly weird way of achieving this, we could just have HighFrequencyTick() return an event)
		if (gScreenSaverModule)
			gScreenSaverModule->HighFrequencyTick();

		if (TickMethod == ETickMethod::Idle)
			usleep(TimeoutMS * 1000);

		return true;
	}

	void SetBlanked(bool blanked)
	{
		//printf("SetBlanked(%d)\n", blanked);
		if (mWindow)
		{
			if (blanked)
				gtk_widget_hide(mWindow);
			else
				gtk_widget_show_all(mWindow);
		}
	}
};

//
// GtkStackSidebar replacement
// - original is great, but it doesn't support icons and it's fiddly to set the sizes (requires child iteration to find the GtkLabel)
// - theoretically you can replace it's GtkListBoxRow's child GtkLabels, but in practice the GtkStack keeps backpointers to the widgets afaics
//   so removing them breaks it
//

struct Sidebar
{
	typedef std::map<GtkListBoxRow*, GtkWidget*> TRowToStackChild;

	static const int SidebarW = 120;
	static const int ButtonW = 100;
	static const int ButtonH = 60;

	GtkWidget* mRoot;
	GtkWidget* mListbox;
	TRowToStackChild mMap;

	static void Static_RowSelected(GtkListBox* listbox, GtkListBoxRow* row, gpointer userData)
	{
		if (Sidebar* sidebar = (Sidebar*)userData)
		{
			GtkWidget* stack_child = sidebar->mMap[row];
			GtkWidget* stack = gtk_widget_get_parent(stack_child);

			gtk_stack_set_visible_child(GTK_STACK(stack), stack_child);
		}
	}

	static Sidebar* Static_Create()
	{
		Sidebar* sidebar = new Sidebar;

		GtkWidget* scroll = gtk_scrolled_window_new(nullptr, nullptr);

		// sidebar normally creates GtkStackSidebar -> GtkScrolledWindow -> GtkViewport -> GtkListBoxRow[] -> GtkLabel
		// currently i don't need it to scroll, so my code will be simpler
		// scrolled listbox (and associated listbox code) in chooser.cpp
		GtkWidget* listbox = gtk_list_box_new();
		g_signal_connect(listbox, "row_selected", G_CALLBACK(Static_RowSelected), sidebar);

		gtk_container_add(GTK_CONTAINER(scroll), listbox);

		sidebar->mRoot = scroll;
		sidebar->mListbox = listbox;

		gtk_widget_set_size_request(scroll, SidebarW, -1);

		return sidebar;
	}

	void AddRow(GtkWidget* stack, const char* pageName, const std::string& iconName)
	{
		GtkWidget* stack_child = gtk_stack_get_child_by_name(GTK_STACK(stack), pageName);

		// add row
		GtkWidget* row = gtk_list_box_row_new();
		gtk_list_box_insert(GTK_LIST_BOX(mListbox), row, -1);

		// add something to the row
		// icons: https://www.manpagez.com/html/gtk/gtk-3.12.0/gtk3-Stock-Items.php
		// or apt install "gtk-3-examples" and run "gtk3-icon-browser"
		GtkWidget* widget;
		if (iconName.length())
			widget = gtk_image_new_from_icon_name(iconName.c_str(), GTK_ICON_SIZE_DIALOG);
		else
			widget = gtk_label_new(pageName);
		gtk_container_add(GTK_CONTAINER(row), widget);

		// set button size
		gtk_widget_set_size_request(widget, ButtonW, ButtonH);

		// connect listbox row_selected to our callback, userdata is the child
		mMap.emplace(GTK_LIST_BOX_ROW(row), stack_child);
	}
};

//
//
//

void AddModules(const ModulesReader& config)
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

		Module* module = ModuleRegistry::Static_Create(moduleName, *moduleSection, gTransientConfig);
		if (!module)
		{
			printf("%s: failed to create module\n", moduleName);
			assert(false);
		}
	}

	gScreenSaverModule = ModuleRegistry::Static_Find<ScreenSaverModule>();
	if (gScreenSaverModule)
		gScreenSaverModule->SetOnScreenSaverBlankedState(InputEater::SetBlanked);
}

//
//
//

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

//
//
//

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

//
//
//

// terrible baseclass name, but feels like abstraction is going in the right direction
class Layout
{
public:
	struct LiveDeviceSetup
	{
		std::string mPath;
		Device* mDevice;
		Page* mPage;
		int mColumn;
	};

	Layout() {}

	virtual void CreateDevices(const HNode* iterNode, LiveDeviceSetup& setup, RefreshHandler& refresh, std::vector<LiveDeviceSetup>& allDevices) = 0;
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, const std::vector<LiveDevice*>& liveDevices) = 0;

	static Layout* CreateLayoutFromNode(const HNode* node, GtkOrientation orientation);

	const std::vector<Device*> GetDevices() const { return mChildDevices; }
	const std::vector<Layout*> GetLayouts() const { return mChildLayouts; }

protected:
	void Internal_CreateDevices(const HNode* node, LiveDeviceSetup& setup, RefreshHandler& refresh, std::vector<LiveDeviceSetup>& allDevices)
	{
		for(const HNode* child : node->mChildren)
		{
			if (Layout* layout = CreateLayoutFromNode(child, GTK_ORIENTATION_VERTICAL)) // TODO: horrible hack
			{
				// recurse
				layout->CreateDevices(child, setup, refresh, allDevices);

				mChildLayouts.push_back(layout);
			}
			else if (Device* device = CreateDevice(child, refresh))
			{
				setup.mPath = BuildPath(child);

				setup.mDevice = device;
				allDevices.push_back(setup);

				// hopefuly remove LiveDevice::Static_GetDevicesForPage()
				mChildDevices.push_back(device);
			}
		}
	}

private:
	std::string BuildPath(const HNode* node)
	{
		std::vector<const HNode*> nodes;
		for(const HNode* visit = node; visit; visit = visit->mParent)
			nodes.push_back(visit);

		std::string path;
		for(int i = nodes.size() - 1; i >= 0; --i)
		{
			path += nodes[i]->mName;
			if (i)
				path += ".";
		}

		return path;
	}

private:
	std::vector<Layout*> mChildLayouts;
	std::vector<Device*> mChildDevices;
};

// column has no meaning
// in yaml: children are devices
class LinearLayout : public Layout
{
public:
	LinearLayout(GtkOrientation orientation)
		: Layout()
		, mOrientation(orientation)
	{
	}

	virtual void CreateDevices(const HNode* iterNode, LiveDeviceSetup& setup, RefreshHandler& refresh, std::vector<LiveDeviceSetup>& allDevices) override
	{
		Internal_CreateDevices(iterNode, setup, refresh, allDevices);
	}
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, const std::vector<LiveDevice*>& liveDevices) override;

private:
	GtkOrientation mOrientation;
};

// each child LiveDevice has an mColumn
// in yaml: children are the columns, column's children are devices
class GridLayout : public Layout
{
public:
	GridLayout() : Layout() {}

	virtual void CreateDevices(const HNode* iterNode, LiveDeviceSetup& setup, RefreshHandler& refresh, std::vector<LiveDeviceSetup>& allDevices) override
	{
		for(const HNode* columnNode : iterNode->mChildren)
		{
			int column;
			bool ok = atoi_safe(columnNode->mName.c_str(), column);
			assert(ok);

			setup.mColumn = column;

			Internal_CreateDevices(columnNode, setup, refresh, allDevices);
		}
	}
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, const std::vector<LiveDevice*>& liveDevices) override;
};

Layout* Layout::CreateLayoutFromNode(const HNode* node, GtkOrientation orientation)
{
	if (const char* value = node->GetValue("layout"))
	{
		EPageLayout layout;
		if (PageLayoutFromString(value, layout))
		{
			switch(layout)
			{
			case EPageLayout::Grid:
				return new GridLayout;
				break;
			case EPageLayout::Linear:
				{
					// note: param 'orientation' is now a default
					if (const char* value = node->GetValue("orient"))
						if (!strcmp(value, "vertical")) // beware: this string exists elsewhere
							orientation = GTK_ORIENTATION_VERTICAL;
						else if (!strcmp(value, "horizontal"))
							orientation = GTK_ORIENTATION_HORIZONTAL;
						else
							assert(false);

					return new LinearLayout(orientation);
				}
				break;
			default:
				assert(false);
			}
		}
	}

	return nullptr;
}

std::map<const Page*, Layout*> gLayoutMap; // TODO: fix leak - nothing deletes the 'Layout's contained in the gLayoutMap
std::map<Device*, LiveDevice*> gDeviceMap; // TODO: we can avoid this by just creating the LiveDevice when we create the device

void CreateDevicesAndUI(RefreshHandler& refresh)
{
	std::vector<Layout::LiveDeviceSetup> allDevices;
	int badID = 100;

#ifdef USE_YAML_LOADER
	std::string layoutFileName = std::string(DataPath) + "/" + "layout.yaml";
	const HNode* rootNode = LoadLayout(layoutFileName.c_str());
#else
	const HNode* rootNode = LoadPages(DataPath);
#endif

	// Load Devices from .page files (for Sources, the actual data will be filed in later)
	gLayoutMap.clear();
	for(const HNode* pageNode : rootNode->mChildren)
	{
		Page* page = Page::Static_Add(*pageNode);

		Layout::LiveDeviceSetup setup;
		setup.mPage = page;

		GtkOrientation orientation = (page->mLocation == EPageLocation::Gutter) ? GTK_ORIENTATION_HORIZONTAL : GTK_ORIENTATION_VERTICAL; // TODO: horrible hack
		Layout* layout = Layout::CreateLayoutFromNode(pageNode, orientation);
		assert(layout);
		gLayoutMap.emplace(page, layout);
		layout->CreateDevices(pageNode, setup, refresh, allDevices);
	}

	// Create LiveDevices for all Devices
	for(Layout::LiveDeviceSetup& setup : allDevices)
	{
		Device* device = setup.mDevice;
		printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
		device->mIDInt = badID++;

		LiveDevice* liveDevice = LiveDevice::Static_AddUninitDevice(
			device, 
			std::string(device->mName.mText),
			setup.mPage,
			setup.mColumn);
		gDeviceMap.emplace(device, liveDevice);
	}

	// probably should be a better way to manage this
	// we can't kill it when the loader goes out of scope
	delete rootNode;
}

GtkWidget* LinearLayout::CreatePage(GtkUIFactoryState& globals, const std::vector<LiveDevice*>& liveDevices)
{
	GtkWidget* box = gtk_box_new(mOrientation, 0);

	// fix for box's container_add doesn't auto-fill
	if (GTK_IS_BOX(globals.mAttachParent))
		gtk_box_pack_start(GTK_BOX(globals.mAttachParent), box, true, true, 0);
	else
		gtk_container_add(GTK_CONTAINER(globals.mAttachParent), box);

	GtkWidget* oldParent = globals.mAttachParent;
	globals.mAttachParent = box;

	for(LiveDevice* liveDevice : liveDevices)
	{
		std::vector<UIControl*> controls;
		bool shouldFillParent = false;
		liveDevice->CreateUI(&globals, controls, shouldFillParent);

		bool packExpand = false;
		bool packFill = false;
		int packPadding = 5; // previously we used grid, which assumed spacing 0
		if (shouldFillParent)
		{
			packExpand = true;
			packFill = true;
			packPadding = 0;
		}

		for(UIControl* control : controls)
		{
			GtkUIControl* native = (GtkUIControl*)control->mImpl;

			if (native->GetNeedsAdd()) // weird quirk: contained objects have already been added
			{
				GtkWidget* widget = native->GetWidget();

				gtk_box_pack_start(GTK_BOX(globals.mAttachParent), widget, packExpand, packFill, packPadding);
			}
		}
	}

	globals.mAttachParent = oldParent;

	return box;
}

GtkWidget* GridLayout::CreatePage(GtkUIFactoryState& globals, const std::vector<LiveDevice*>& liveDevices)
{
	GtkWidget* grid = gtk_grid_new();
	gtk_container_add(GTK_CONTAINER(globals.mAttachParent), grid);

	// temporarily patch globals.mAttachParent to be the grid (as we're adding a level of hierarchy).
	// note that in CreateUI() through to GtkUIControl creation it will only be the prospective parent.
	// it can only be assumed actually attached in GtkUIControl::PostAttach() later.
	GtkWidget* oldParent = globals.mAttachParent;
	globals.mAttachParent = grid;

	static const int MaxColumns = 2;
	int row[MaxColumns]; // row number for each of the columns
	memset(row, 0, sizeof(row));

	for(LiveDevice* liveDevice : liveDevices)
	{
		Device* device = liveDevice->GetDevice();

		int colIdx = liveDevice->GetColumn();
		int rowIdx = row[colIdx];
		
		std::vector<UIControl*> controls;
		bool dummy;
		liveDevice->CreateUI(&globals, controls, dummy);

		// each column in the .ini is actually two columns of grid; button + slider (slider is optional)
		for(int x = 0; x < std::min(controls.size(), (size_t)2); ++x)
		{
			UIControl* control = controls[x];
			GtkUIControl* native = (GtkUIControl*)control->mImpl;

			{
				GtkWidget* widget = native->GetWidget();

				gtk_grid_attach(GTK_GRID(grid), widget, colIdx * MaxColumns + x, rowIdx, 1, 1);
			}
		}

		row[colIdx]++;
	}

	globals.mAttachParent = oldParent;

	return grid;
}

static void InitLiveDevicesForLayout(GtkWidget* box, GtkCssProvider* provider, Layout* layout)
{
	GtkUIFactoryState globals;
	globals.mAttachParent = box;
	globals.mProvider = provider;
	// globals.mCallbackParam will be set later

	std::vector<LiveDevice*> pageDevices;
#if 0	
	LiveDevice::Static_GetDevicesForPage(page, pageDevices);
#else	
	std::vector<Device*> devices = layout->GetDevices();
	for(Device* device : devices)
	{
		LiveDevice* liveDevice = gDeviceMap[device];
		pageDevices.push_back(liveDevice);
	}
#endif
	GtkWidget* container = layout->CreatePage(globals, pageDevices);

	for(LiveDevice* liveDevice : pageDevices)
	{
		liveDevice->PostAttach();
	}

	// recurse
	for(Layout* layout : layout->GetLayouts())
	{
		InitLiveDevicesForLayout(container, provider, layout);
	}
}

static void InitLiveDevicesForPage(GtkWidget* box, GtkCssProvider* provider, const Page* page)
{
	Layout* layout = gLayoutMap[page];
	assertm(layout, "unrecognised page");
	InitLiveDevicesForLayout(box, provider, layout);
}

//
//
//

class PageLocationHandler
{
public:
	PageLocationHandler(EPageLocation pageLocation, GtkCssProvider* provider)
		: mPageLocation(pageLocation)
		, mProvider(provider)
	{
	}

	void HandlePages()
	{
		for(const Page* page : Page::gPages)
			if (page->mLocation == mPageLocation)
				HandlePage(page);
	}

protected:
	void Internal_Create(GtkWidget* parent, const Page* page)
	{
		InitLiveDevicesForPage(parent, mProvider, page);
	}

	virtual void HandlePage(const Page* page) = 0;

private:
	EPageLocation mPageLocation;
	GtkCssProvider* mProvider;
};

class StackPageLocationHandler : public PageLocationHandler
{
public:
	StackPageLocationHandler(GtkCssProvider* provider, GtkWidget* stack, Sidebar& sidebar)
		: PageLocationHandler(EPageLocation::Stack, provider)
		, mStack(stack)
		, mSidebar(sidebar)
	{
	}

protected:
	virtual void HandlePage(const Page* page) override
	{
		const char* pageName = page->mName.c_str();
		printf("add page %s\n", pageName);

		// create a container
		GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
		assert(vbox);

		// add contents
		Internal_Create(vbox, page);

		// add vbox to stack
		gtk_stack_add_titled(GTK_STACK(mStack), vbox, pageName, pageName);

		// register with sidebar
		mSidebar.AddRow(mStack, pageName, page->mIcon);		
	}

private:
	GtkWidget* mStack;
	Sidebar& mSidebar;
};

class GutterPageLocationHander : public PageLocationHandler
{
public:
	GutterPageLocationHander(GtkCssProvider* provider, GtkWidget* parent)
		: PageLocationHandler(EPageLocation::Gutter, provider)
		, mParent(parent)
	{
	}

protected:
	virtual void HandlePage(const Page* page) override
	{
		Internal_Create(mParent, page);
	}

private:
	GtkWidget* mParent;
};

//
//
//

struct GtkState
{
	GtkApplication* mApp = nullptr;
	GtkWindow* mWindow = nullptr;
	GtkCssProvider* mProvider = nullptr;
	Sidebar* mSidebar = nullptr;
} gApplicatonState;

constexpr guint gTimerIntervalS = 1;
constexpr bool  gTimerDebugExceedTimer = false;
constexpr bool  gTimerSpam = false;
constexpr bool  gTimerWarn = true; // imo you'd be mad to turn this off

static void GtkActivate(GtkApplication* app, gpointer user_data)
{
	printf("GtkActivate\n");

	// match pi dimensions for testing
	int width = 800, height = 444;
	bool fullscreen = false;

	// create window to fill workspace
	// note: workarea is just fullscreen area under wayland
	GdkDisplay* display = gdk_display_get_default();
	GdkMonitor* monitor = gdk_display_get_primary_monitor(display);
	if (!monitor)
	{
		// running from console i currently don't get a primary, but there are still monitors
		// find the first..
		for(int i = 0; i < gdk_display_get_n_monitors(display) && !monitor; ++i)
			monitor = gdk_display_get_monitor(display, i);
	}

	if (monitor)
	{
		GdkRectangle rect;
		gdk_monitor_get_geometry(monitor, &rect);

		if (rect.width == 800 && rect.height == 480)
			fullscreen = true;
	}

	#ifdef DEBUG_NARROW_WINDOW
	width -= 400;
	#endif

	GtkWidget* window = gtk_application_window_new(app);
	gApplicatonState.mWindow = GTK_WINDOW(window);
	gtk_window_set_title(GTK_WINDOW(window), WindowTitle);
	if (fullscreen)
		gtk_window_maximize(GTK_WINDOW(window));
	else
		gtk_window_set_default_size(GTK_WINDOW(window), width, height);

	g_signal_connect(G_OBJECT(window), "key_press_event", G_CALLBACK(GtkKeyPressed), NULL);

	// css
	{
		const char* css = "scale slider { min-width: 40px; min-height: 40px; }";
		gApplicatonState.mProvider = gtk_css_provider_new();//gtk_css_provider_load_from_path(provider, "gtktut01.css", NULL);
		gboolean ok = gtk_css_provider_load_from_data(gApplicatonState.mProvider, css, strlen(css), nullptr);
	}

	// create outer vertical box
	GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	gtk_container_add(GTK_CONTAINER(window), vbox);

	// create upper area (page selection and page body)
	{
		gApplicatonState.mSidebar = Sidebar::Static_Create();

		// stack: afaics one uber high page which the sidebar scrolls to individual pages of
		GtkWidget* stack = gtk_stack_new();
		assert(stack);
		gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);

		StackPageLocationHandler pageHandler(gApplicatonState.mProvider, stack, *gApplicatonState.mSidebar);
		pageHandler.HandlePages();

		// the stack selects children, so put it inside a scrollable (it should be a child of rscroll)
		GtkWidget* rscroll = gtk_scrolled_window_new(nullptr, nullptr);
		gtk_container_add(GTK_CONTAINER(rscroll), stack);

		if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
		{
			// add things to hbox
			gtk_box_pack_start(GTK_BOX(hbox), gApplicatonState.mSidebar->mRoot, false, false, 0);
			gtk_box_pack_start(GTK_BOX(hbox), rscroll, true, true, 0); // consume all remaining space

			// add the hbox to the vbox (expanded to max remaining size and filling)
			gtk_box_pack_start(GTK_BOX(vbox), hbox, true, true, 0);
		}
	}

	// add separator between areas
	GtkWidget* separator = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
	gtk_box_pack_start(GTK_BOX(vbox), separator, false, false, 0);

	// add gutter
	if (GtkWidget* bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		// add gutter controls
		GutterPageLocationHander pageHandler(gApplicatonState.mProvider, bottom);
		pageHandler.HandlePages();

		// add ourselves to vbox
		gtk_box_pack_start(GTK_BOX(vbox), bottom, false, false, 0);
	}

	// show
	gtk_widget_show_all(window);

	// hide ;)
	LiveDevice::Static_PostCreate();

	// add tick
	gTimerHandle = g_timeout_add_seconds(gTimerIntervalS, GtkTimerUpdate, nullptr);

	//
	ModuleRegistry::Static_InitMainWindow(gApplicatonState.mWindow);//ScreenSaver::Static_Init(gApplicatonState.mWindow);

	// pass vbox, rather than window ('window' causes slow animation)
	InputEater::Init(vbox, width, height, fullscreen);

	printf("end of GtkActivate\n");
}

void GtkShutdown()
{
	printf("shutdown\n");

	g_object_unref(gApplicatonState.mProvider);
	delete gApplicatonState.mSidebar;

	InputEater::Done();
	gTimerHandle = 0;
}

//
//
//

gboolean GtkTimerUpdate(gpointer data)
{
	if (!gTimerHandle)
	{
		// ideally, shutdown() would remove the timer established with g_timeout_add_seconds() instead
		printf("timer event after shutdown\n");
		return false;
	}

	gint64 startTimeUs = g_get_monotonic_time();

	#ifdef DEBUG_QUIT_FROM_TIMER
    g_application_quit(G_APPLICATION(gApplicatonState.mApp));
	return false;
	#endif

	#ifdef MESSAGE_DEBUG
	const bool loggingEnabled = true;
	#else
	const bool loggingEnabled = false;
	#endif

	#ifdef DEBUG_MEMORY
	#else
	if (loggingEnabled)
		printf("Msg: Timer %d\n", gTimerHandle);
	#endif

	// tick modules before ui on the rationale that ui might want to read things acquired in the module tick
	// which seems more useful than modules wanting to read from ui state
	ModuleRegistry::Static_Tick();

	#ifdef DEBUG_NO_REFRESH
	#else
	if (bool applyRefresh = RefreshHandler::Static_Tick(loggingEnabled))
	{
	}
	#endif

	LiveDevice::Static_SyncUpdate();

	#ifdef DEBUG_MEMORY
	rusage r_usage;
	getrusage(RUSAGE_SELF,&r_usage);
	printf("Memory usage: %ld kilobytes\n",r_usage.ru_maxrss); // valgrind will affect this
	#endif

	#if 0
	gint wx, wy, ww, wh;
	gtk_window_get_position(gApplicatonState.mWindow, &wx, &wy);
	gtk_window_get_size(gApplicatonState.mWindow, &ww, &wh);
	printf("window: x:%d y:%d w:%d h:%d\n", wx, wy, ww, wh);
	#endif

	gTransientConfig.Flush();

	if (gTimerDebugExceedTimer)
		sleep(1); // simulate slow updates and also reproduces the ui hang issue

	#ifdef QUIT_AFTER_N_TICKS
	static int timer = 0;
	if (++timer > 10)
		g_application_quit(G_APPLICATION(gApplicatonState.mApp));
	#endif

	// check for potential ui hangs
	gint64 endTimeUs = g_get_monotonic_time();
	gint64 durationUs = endTimeUs - startTimeUs;
	gint64 durationMs = durationUs / 1000;
	float durationS = (float)durationMs / 1000.0f;
	if (gTimerSpam)
		printf("durationS:%.02f gTimerInterval:%.02f\n", durationS, (float)gTimerIntervalS);
	if (gTimerWarn && durationS >= gTimerIntervalS)
	{
		// gtk really doesn't like this!
		// feels something like it gives the app priority over servicing it's input queues and the ui stops responding, but we keep getting ticks
		printf("GtkTimerUpdate() duration (%.02f seconds) exceeded gTimerInterval (%.02f) - expect ui issues\n", durationS, (float)gTimerIntervalS);
	}

	bool continueTimer = true;
	return continueTimer;
}

//
//
//

gboolean GtkKeyPressed(GtkWidget* self, GdkEventKey* event, gpointer user_data)
{
	//printf("key pressed: %s %x (%d)\n", event->string, event->keyval, event->hardware_keycode);

	switch(event->keyval)
	{
	case GDK_KEY_AudioPause:
	case GDK_KEY_AudioPlay:
		ModuleRegistry::Static_PauseToggled();
		break;
	}

	return false;
}

//
//
//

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

//
//
//

int main(int argc,char** argv)
{
	#if 0
	while(true) // debug leak in wf-panel-pi: pulse.c pa_cb_subscription() should only g_idle_add() if (!vol->pa_idle_timer)
		system("pactl list | grep -c module-loopback");
	#endif

	//MJPEG::Static_Test(MJPEG::HostInfo("192.168.86.204", 8081)); // pizero-cam
	//MJPEG::Static_Test(MJPEG::HostInfo("192.168.86.26", 8081)); // pi2-ir

	#if 0
	//bool active = ScreenSaver::Static_IsActive();
	//printf("active=%d\n", active);
	ScreenSaver::Static_Activate();
	return 0;
	#endif

	int status = 0;
	{
		PropertyData_RegisterCopyFuncs();

		std::string   secretsFileName = std::string(DataPath) + "/" + "secrets.ini";
		std::string   modulesFileName = std::string(DataPath) + "/" + "modules.ini";
		std::string transientFileName = std::string(DataPath) + "/" + "transient.ini";

		SecretsReader secretsConfig(secretsFileName.c_str());
		ModulesReader modulesConfig(modulesFileName.c_str());
		gTransientConfig.Init(transientFileName.c_str());

		#ifdef USE_UNIT_TESTS
		{
			UnitTests tests(secretsConfig, modulesConfig);
			tests.Run();
		}
		#else
		RefreshHandler refresh;
		UIMain* uiMain = CreateUIMain();

		AddModules(modulesConfig);
		LiveDevice::Static_Init(uiMain);
		AddSources(secretsConfig, modulesConfig);

		for(int i = 1; i < argc; ++i)
			if (!strcmp(argv[i], "-list"))
			{
				ListDevicesFromPopulate();
				return 0;
			}

		CreateDevicesAndUI(refresh);

		const char* display = getenv("DISPLAY");
		const char* waylandDisplay = getenv("WAYLAND_DISPLAY");
		printf("starting gtk application DISPLAY=[%s] WAYLAND_DISPLAY=[%s]\n", display, waylandDisplay);

		#if 1 // can disable for basic valgrind use (optionally: run with -list)
		GApplicationFlags flags;
		#if GLIB_CHECK_VERSION(2, 74, 0)
		flags = G_APPLICATION_DEFAULT_FLAGS;
		#else
		flags = G_APPLICATION_FLAGS_NONE;
		#endif

		//flags = GApplicationFlags(flags | G_APPLICATION_IS_SERVICE);

		GtkApplication* app = gtk_application_new ("org.gtk.example", flags);
		gApplicatonState.mApp = app;
		g_signal_connect(app, "activate", G_CALLBACK(GtkActivate), NULL);
		g_signal_connect(app, "shutdown", G_CALLBACK(GtkShutdown), NULL);

		status = g_application_run(G_APPLICATION(app), argc, argv);
		printf("g_application_run() returned %d\n", status);

		// afaics this isn't leaking, despite a refcount of 1
	    //printf("ref = %d\n", G_OBJECT(gApplicatonState.mWindow)->ref_count);
		//g_object_unref(gApplicatonState.mWindow);
		//gApplicatonState.mWindow = nullptr;

		g_object_unref(app);
		gApplicatonState.mApp = nullptr;
		#endif

		delete uiMain;
		#endif
	}

	// run this after MessageWorker has gone out of scope, as it may read PropertyData/Defs
	LiveDevice::Static_CleanUp();
	FreeSources();
	Page::Static_Done();
	PropertyBinding::Done();
	Reflectable::Static_Done();
	ModuleRegistry::Static_Done();

	return status;
}
