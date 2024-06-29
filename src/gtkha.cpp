// to build, needs apt packages:
// - build-essential: for gcc etc
// - gtk:	libgtk-3-dev 
// - curl: libcurl4-openssl-dev (since i use openssl)
// - alsa: libasound2-dev
// - mpd:	libmpdclient-dev
// - saver: libxss-dev # contains scrnsaver.h
// 
// gtk
// - https://docs.gtk.org/gtk3/getting_started.html
// - ToggleButton: https://python-gtk-3-tutorial.readthedocs.io/en/latest/button_widgets.html
//
// wsl
// - install wsl2
// - gwsl (from Store) will give you x. it also has pulseaudio integrated - sound works in some apps, but i can't get mpd to use it
// - install vscode (from .deb file)
// - to debug: install gdb from apt and ensure .vscode/settings.json exists to set the cwd

#include "common.h"
#include <gtk/gtk.h>
#include <gdk/gdk.h> // for GTK_CHECK_CAST?
#include <sys/resource.h>
#include "Util/JsonBuf.h"
#include "Util/ConfigFile.h"
#include "Util/ScreenSaver.h"
#include "Util/MJPEG.h"
#include "Util/DirIter.h"
#include "Device/Sources/Hue/Hue.h"
#include "Device/Sources/Nest/Nest.h"
#include "Device/Sources/Alsa/Alsa.h"
#include "Device/Sources/Script/Script.h"
#include "Device/Sources/MPD/MPDVolume.h"
#include "Device/Sources/MPD/MPDMain.h"
#include "Device/Readers/Toggles/Toggles.h"
#include "Device/Readers/Buttons/Buttons.h"
#include "Device/Readers/Selects/Selects.h"
#include "Device/Readers/Images/Images.h"
#include "Device/Readers/Sliders/Sliders.h"
#include "Device/Readers/Labels/Labels.h"
#include "Device/Readers/Separators/Separators.h"
#include "Device/Refresh.h"
#include "Device/Page.h"
#include "LiveDevice.h"
#include "Property/PropertyBinding.h"
#include "Worker.h"
#include "MPD/MPD.h"
#include "MPD/Chooser.h"
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIMain.h"

#define USE_SPARKFUN
#define DEBUG_MEMORY
//#define DEBUG_QUIT_FROM_TIMER
//#define DEBUG_NO_REFRESH
//#define DEBUG_NARROW_WINDOW
#define USE_SCRIPTS // use builtin hue when disabled
//#define YAML_TEST // needs yaml-cpp in cmake

const char* WindowTitle = "Another Home Assistant";

Curl gCurl;
std::vector<Source*> gSources;
std::vector<Reader*> gReaders;
MPD gMPD;
Chooser gChooser(gMPD);
GtkWidget* gClockLabel;
int gTimerHandle;

gboolean GtkTimerUpdate(gpointer data);
gboolean GtkKeyPressed(GtkWidget* self, GdkEventKey* event, gpointer user_data);

//
//
//

#ifdef YAML_TEST
#include <yaml-cpp/yaml.h>
void YamlNode(const YAML::Node& node, int indent)
{
	for(YAML::const_iterator it = node.begin(); it != node.end(); ++it) // is modern iteration possible instead?
	{
		const std::string key = it->first.as<std::string>();

		for(int i = 0; i < indent; ++i)
			printf("  ");

		YAML::NodeType::value type = it->second.Type();
		if (type == YAML::NodeType::Scalar)
		{
			const std::string& valueAsString = it->second.as<std::string>();
			printf("%s: %s\n", key.c_str(), valueAsString.c_str());
		}
		else
		{
			printf("%s\n", key.c_str());

			const YAML::Node& valueAsNode = it->second.as<YAML::Node>();
			if (!valueAsNode.IsNull())
				YamlNode(valueAsNode, indent + 1);
		}
	}
}

void YamlTest()
{
	YAML::Node config = YAML::LoadFile("layout.yaml"); // i think this throw()s on error or something mad
	YamlNode(config, 0);
	printf("YamlTest()\n");
}
#endif

//
//
//

const ConfigFile::Section& GetSection(const ConfigFile& config, const char* name)
{
	if (const ConfigFile::Section* configSection = config.GetSection(name))
		return *configSection;

	printf("%s: failed to find section\n", name);
	exit(1);
}

void AddSources(const ConfigFile& config)
{
	Page::Static_Init();

	// we only want one of each of these
	// also note that they have a section pointer passed to them
	#ifdef USE_SCRIPTS
	#else
	gSources.push_back(new HueSource(GetSection(config, "hue")));
	#endif
	gSources.push_back(new NestSource(GetSection(config, "nest")));
	gSources.push_back(new AlsaSource(GetSection(config, "alsa")));
	gSources.push_back(new MPDVolumeSource(GetSection(config, "mpd"), gMPD)); // TODO: should pass "mpdvolume", then fix ini files to reference that instead
	gSources.push_back(new MPDMainSource(GetSection(config, "mpdmain"), gMPD));
	
	#ifdef USE_SCRIPTS
	// yet anything with [script] should make a new source
	// since we can iterate matching sections, we can also pass the section pointer to each instance
	for(const ConfigFile::Section& section : config.GetSections())
	{
		// dup from Reader::CreateDevicesFromConfig()
        size_t delimitIndex = section.m_name.find_last_of(':');
        std::string sectionName = section.m_name.substr(0, delimitIndex);

		if (sectionName == "script")
		{
			gSources.push_back(new ScriptSource(section));
		}
	}
	#endif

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

void CreateDevicesAndUI(const ConfigFile& config)
{
	std::vector<Device*> allDevices;
	int badID = 100;

	// Gather .page files
	std::vector<std::string> pageFiles;
	if (chdir("data") == 0)
	{
		DirIter dirIter;
		DirIter::File file;
		while(dirIter.Next(file))
		{
			const char* ext = strrchr(file.m_name.c_str(), '.');

			if (file.m_isDir == false && ext && !strcmp(ext, ".page"))
				pageFiles.push_back(std::string("data/") + file.m_name);
		}

		chdir("..");
	}
	std::sort(pageFiles.begin(), pageFiles.end());

	// Load Devices from .page files (for Sources, the actual data will be filed in later)
	for(std::string& filename : pageFiles)
	{
		ConfigFile config(filename.c_str());

		// Setup page
		const Page* page = nullptr;
		if (const ConfigFile::Section* pageSection = config.GetSection("page"))
			page = Page::Static_Add(*pageSection);
		else
		{
			printf("%s: page file missing [page]\n", filename.c_str());
			continue;
		}

		// Setup devices on page
		for(const ConfigFile::Section& section : config.GetSections())
		{
			// parse into section[:column]
			size_t delimitIndex = section.m_name.find_last_of(':');
			std::string sectionName = section.m_name.substr(0, delimitIndex);
			int column = 0;
			if (delimitIndex != std::string::npos)
				column = atoi(section.m_name.c_str() + delimitIndex + 1);

			// create device (from either Source or Reader)
			for(Source* source : gSources)
				if (source->GetName() == sectionName)
				{
					if (Device* device = source->CreateDeviceFromSection(section, page, column))
						allDevices.push_back(device);
				}
			for(Reader* reader : gReaders)
				if (reader->GetName() == sectionName)
					if (Device* device = reader->CreateDeviceFromSection(section, page, column))
					{
						allDevices.push_back(device);
						gRefreshHandler.mReaderDevices.push_back(device);
					}
		}
	}
	gRefreshHandler.mSources = &gSources;

	// Create LiveDevices for all Devices
	for(Device* device : allDevices)
	{
		printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
		device->mIDInt = badID++;

		LiveDevice::Static_AddUninitDevice(
			device, 
			device->Property(DeviceFactory::Prop_Name).GetString(),
			device->mPage);
	}
}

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

static void CreatePage_Gutter(GtkUIFactoryState& globals, const std::vector<LiveDevice*>& liveDevices)
{
	for(LiveDevice* liveDevice : liveDevices)
	{
		bool useExpandPackingInParent = false;
		liveDevice->CreateUI(&globals, useExpandPackingInParent);

		bool packExpand = false;
		bool packFill = false;
		int packPadding = 5; // previously we used grid, which assumed spacing 0
		if (useExpandPackingInParent)
		{
			packExpand = true;
			packFill = true;
			packPadding = 0;
		}

		for(UIControl* control : liveDevice->GetControls())
		{
			GtkUIControl* native = (GtkUIControl*)control->mImpl;

			if (native->GetNeedsAdd()) // weird quirk: contained objects have already been added
			{
				GtkWidget* widget = native->GetWidget();

				gtk_box_pack_start(GTK_BOX(globals.mAttachParent), widget, packExpand, packFill, packPadding);
			}
		}
	}
}

static void CreatePage_Grid(GtkUIFactoryState& globals, const std::vector<LiveDevice*>& liveDevices)
{
	GtkWidget* grid = gtk_grid_new();
	gtk_container_add(GTK_CONTAINER(globals.mAttachParent), grid);

	// temporarily patch globals.mAttachParent to be the grid (as we're adding a level of hierarchy).
	// note that in CreateUI() through to GtkUIControl creation it will only be the prospective parent.
	// it can only be assumed actually attached in GtkUIControl::PostAttach() later.
	GtkWidget* oldParent = globals.mAttachParent;
	globals.mAttachParent = grid;

	int row[Device::MaxColumns]; // row number for each of the columns
	memset(row, 0, sizeof(row));

	for(LiveDevice* liveDevice : liveDevices)
	{
		Device* device = liveDevice->GetDevice();

		int colIdx = device->mColumn;
		int rowIdx = row[colIdx];
		bool dummy;
		liveDevice->CreateUI(&globals, dummy);

		// each column in the .ini is actually two columns of grid; button + slider (slider is optional)
		std::vector<UIControl*>& controls = liveDevice->GetControls();
		for(int x = 0; x < std::min(controls.size(), (size_t)2); ++x)
		{
			UIControl* control = controls[x];
			GtkUIControl* native = (GtkUIControl*)control->mImpl;

			{
				GtkWidget* widget = native->GetWidget();

				gtk_grid_attach(GTK_GRID(grid), widget, colIdx * Device::MaxColumns + x, rowIdx, 1, 1);
			}
		}

		row[colIdx]++;
	}

	globals.mAttachParent = oldParent;
}

enum class EPageLayout
{
	Default,
	Gutter,
};

static void InitLiveDevicesForPage(GtkWidget* box, GtkCssProvider* provider, const Page& page, EPageLayout pageLayout)
{
	GtkUIFactoryState globals;
	globals.mAttachParent = box;
	globals.mProvider = provider;
	// globals.mCallbackParam will be set later

	std::vector<LiveDevice*> pageDevices;
	LiveDevice::Static_GetDevicesForPage(&page, pageDevices);

	switch(pageLayout)
	{
	case EPageLayout::Default:
		CreatePage_Grid(globals, pageDevices);
		break;
	case EPageLayout::Gutter:
		CreatePage_Gutter(globals, pageDevices); 
		break;
	}

	for(LiveDevice* liveDevice : pageDevices)
	{
		for(UIControl* control : liveDevice->GetControls())
		{
			GtkUIControl* native = (GtkUIControl*)control->mImpl;

			native->PostAttach();
		}
	}
}

//
//
//

static void ActivatePage(GtkWidget* window, GtkWidget* stack, Sidebar& sidebar, GtkCssProvider* provider, const Page& page)
{
	const char* pageName = page.mName.c_str();
	if (*pageName =='_')
		return; // page names starting _ will be handled elsewhere (potentially "gutter")

	printf("add page %s\n", pageName);

	// create a container
	GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	assert(vbox);

	// add contents
	InitLiveDevicesForPage(vbox, provider, page, EPageLayout::Default);

	if (page.mName == "Play") // TODO: filthy hardcode
		gChooser.Attach(window, vbox, provider, true);

	// add vbox to stack
	gtk_stack_add_titled(GTK_STACK(stack), vbox, pageName, pageName);

	// register with sidebar
	sidebar.AddRow(stack, pageName, page.mIcon);
}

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

		for(const Page* page : Page::gPages)
		{
			ActivatePage(window, stack, *gApplicatonState.mSidebar, gApplicatonState.mProvider, *page);
		}

		if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
		{
			// add things to hbox
			gtk_box_pack_start(GTK_BOX(hbox), gApplicatonState.mSidebar->mRoot, false, false, 0);
			gtk_box_pack_start(GTK_BOX(hbox), stack, true, true, 0); // consume all remaining space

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
		if (const Page* page = Page::Static_Find("_gutter"))
			InitLiveDevicesForPage(bottom, gApplicatonState.mProvider, *page, EPageLayout::Gutter);

		// add ourselves to vbox
		gtk_box_pack_start(GTK_BOX(vbox), bottom, false, false, 0);
	}

	// show
	gtk_widget_show_all(window);

	// hide ;)
	LiveDevice::Static_PostCreate();

	// add tick
	gTimerHandle = g_timeout_add_seconds(1, GtkTimerUpdate, nullptr);

	//
	ScreenSaver::Static_Init(gApplicatonState.mWindow);

	printf("end of GtkActivate\n");
}

void GtkShutdown()
{
	printf("shutdown\n");

	gChooser.Detach();

	g_object_unref(gApplicatonState.mProvider);
	delete gApplicatonState.mSidebar;

	gTimerHandle = 0;
}

//
//
//

struct LaggedScreenSaver
{
	void Init()
	{
		printf("sanity check on screensaver...\n"); // did you remember to run gwsl
		unsigned long idleTime;
		ScreenSaver::Static_IsActive(idleTime);
		printf("ok\n");
	}

	void Tick()
	{
		unsigned long idleTime;
		mCurInScreenSaver = ScreenSaver::Static_IsActive(idleTime);

		mInScreenSaver = mCurInScreenSaver || mOldInScreenSaver;

		mOldInScreenSaver = mCurInScreenSaver;
	}

	// if we're in the screen saver this tick (second)
	// or (more usefully for this case) we've left the screen saver within the last tick
	bool IsInScreenSaver() const 
	{
		return mInScreenSaver;
	}

private:
	bool mOldInScreenSaver = false;
	bool mCurInScreenSaver = false;

	bool mInScreenSaver = false;
} gLaggedScreenSaver;

gboolean GtkTimerUpdate(gpointer data)
{
	if (!gTimerHandle)
	{
		// ideally, shutdown() would remove the timer established with g_timeout_add_seconds() instead
		printf("timer event after shutdown\n");
		return false;
	}

	#ifdef DEBUG_QUIT_FROM_TIMER
    g_application_quit(G_APPLICATION(gApplicatonState.mApp));
	return false;
	#endif

	const bool loggingEnabled = Worker::Static_IsLoggingEnabled();

	#ifdef DEBUG_MEMORY
	#else
	if (loggingEnabled)
		printf("Msg: Timer %d\n", gTimerHandle);
	#endif

	gLaggedScreenSaver.Tick();

	#ifdef DEBUG_NO_REFRESH
	#else
	if (bool applyRefresh = gRefreshHandler.Tick(loggingEnabled))
	{
	}
	#endif

	LiveDevice::Static_SyncUpdate();

	if (gClockLabel) // this can be done with a "Labels" calling "date"
	{
		// alt, exec: date +"%a %d/%m/%Y %H:%M"
		time_t rawTime;
		time(&rawTime);
		struct tm* timeInfo = localtime(&rawTime);
		char* timeString = asctime(timeInfo);

		// https://docs.gtk.org/Pango/pango_markup.html
		char fmtTime[256];
		sprintf(fmtTime, "<big>%s</big>", timeString);

		gtk_label_set_markup(GTK_LABEL(gClockLabel), fmtTime);
	}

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

	// temp
	#ifdef USE_SPARKFUN
		#if 0
		system("./spark_tick.py");
		#else
		time_t timer = time(NULL);
		struct tm* tm_info = localtime(&timer);
		char timeBuffer[64];
		strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", tm_info);

		char cmdBuffer[256];
		sprintf(cmdBuffer, "./sparkfun/client.py text %s", timeBuffer);
		system(cmdBuffer);
		#endif
	#endif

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
		{
			gMPD.TogglePause();

			if (gLaggedScreenSaver.IsInScreenSaver())
			{
				ScreenSaver::Static_Activate();
			}
		}
		break;
	}

	return false;
}

//
//
//

class ChildProcess
{
public:
	ChildProcess(const char** childArgs)
	{
		mPID = fork();
		if (mPID > 0)
		{
			// anything we want to do in this process
			printf("[FORK] parent launched child with pid %d\n", mPID);
		}
		else if (mPID == 0)
		{
			// child process
			printf("[FORK] running as child: ");

			for(const char** arg = childArgs; *arg; ++arg)
				printf("%s ", *arg);
			printf("\n");

			execvp(childArgs[0], (char**)childArgs);
		}
	}
	~ChildProcess()
	{
		if (mPID > 0)
		{
			printf("[FORK] killing child\n");
			kill(mPID,SIGKILL);
		}
	}

	pid_t mPID = -1;
};

//
//
//

void ListDevicesFromPopulate()
{
	JsonBuf jsonBuf;
	WorkerData workerData(jsonBuf, gCurl);

	for(Source* source : gSources)
	{
		std::vector<Device*> devices;
		source->Worker_Populate(workerData, devices);

		for(Device* device : devices)
		{
			DeviceUI* deviceUI = source->CreateDeviceUI(device);

			deviceUI->LogDescription();

			delete deviceUI;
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
	#ifdef YAML_TEST
	YamlTest();
	#endif

	//MJPEG::Static_Test(MJPEG::HostInfo("192.168.86.204", 8081));

	#if 0
	//bool active = ScreenSaver::Static_IsActive();
	//printf("active=%d\n", active);
	ScreenSaver::Static_Activate();
	return 0;
	#endif

	int status = 0;
	{
		#ifdef USE_SPARKFUN
		const char* childArgs[] = 
		{
			"./sparkfun/server.py",
			nullptr,
		};
		ChildProcess child(childArgs);
		#endif

		ConfigFile config("gtkha.ini");
		Worker gWorker; // exposes several static functions
		UIMain* uiMain = CreateUIMain();

		gLaggedScreenSaver.Init();
		LiveDevice::Static_Init(uiMain);
		AddSources(config);

		for(int i = 1; i < argc; ++i)
			if (!strcmp(argv[i], "-list"))
			{
				ListDevicesFromPopulate();
				return 0;
			}

		CreateDevicesAndUI(config);

		#if 1 // can disable for basic valgrind use (optionally: run with -list)
		GApplicationFlags flags;
		#if GLIB_CHECK_VERSION(2, 74, 0)
		flags = G_APPLICATION_DEFAULT_FLAGS;
		#else
		flags = G_APPLICATION_FLAGS_NONE;
		#endif

		GtkApplication* app = gtk_application_new ("org.gtk.example", flags);
		gApplicatonState.mApp = app;
		g_signal_connect(app, "activate", G_CALLBACK(GtkActivate), NULL);
		g_signal_connect(app, "shutdown", G_CALLBACK(GtkShutdown), NULL);

		status = g_application_run(G_APPLICATION(app), argc, argv);
		printf("g_application_run() returned %d\n", status);

		g_object_unref(app);
		gApplicatonState.mApp = nullptr;
		#endif

		delete uiMain;
	}

	// run this after Worker has gone out of scope, as it may read PropertyData/Defs
	LiveDevice::Static_CleanUp();
	FreeSources();
	Page::Static_Done();
	PropertyBinding::Done();
	ScreenSaver::Static_Done();

	return status;
}
