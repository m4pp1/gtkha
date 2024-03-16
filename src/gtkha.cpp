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
#include "Device/Sources/Hue/Hue.h"
#include "Device/Sources/Nest/Nest.h"
#include "Device/Sources/Alsa/Alsa.h"
#include "Device/Sources/Script/Script.h"
#include "Device/Readers/Toggles/Toggles.h"
#include "Device/Readers/Buttons/Buttons.h"
#include "Device/Readers/Selects/Selects.h"
#include "Device/Readers/Images/Images.h"
#include "Device/Readers/Sliders/Sliders.h"
#include "Device/Refresh.h"
#include "Device/Page.h"
#include "LiveDevice.h"
#include "Worker.h"
#include "MPD/MPD.h"
#include "MPD/MPDVolume.h"
#include "MPD/MPDMain.h"
#include "MPD/Chooser.h"
#include "GTK/GTKUIControl.h" // for GtkGlobals

#define DEBUG_MEMORY
//#define DEBUG_QUIT_FROM_TIMER
//#define DEBUG_NO_REFRESH
//#define DEBUG_NARROW_WINDOW
#define USE_SCRIPTS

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

const ConfigFile::Section& GetSection(const ConfigFile& config, const char* name)
{
	if (const ConfigFile::Section* configSection = config.GetSection(name))
		return *configSection;

	printf("%s: failed to find section\n", name);
	exit(1);
}

void AddSources(const ConfigFile& config)
{
	Page::Static_Init(config);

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

	// Source-based devices
	for(Source* source : gSources)
		source->CreateDevicesFromConfig(allDevices);
	gRefreshHandler.mSources = &gSources;

	// Reader-based devices
	for(Reader* reader : gReaders)
	{
		std::vector<Device*> devices;
		reader->CreateDevicesFromConfig(config, devices);

		for(Device* device : devices)
		{
			allDevices.push_back(device);
			gRefreshHandler.mReaderDevices.push_back(device);
		}
	}

	// Create LiveDevices for all Devices
	for(Device* device : allDevices)
	{
		printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
		device->mIDInt = badID++;

		LiveDevice::Static_AddUninitDevice(device, device->mPrettyName, device->mPage);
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

static void CreatePage_Gutter(const GtkGlobals& globals, const std::vector<LiveDevice*>& liveDevices)
{
	for(LiveDevice* liveDevice : liveDevices)
	{
		liveDevice->CreateUI(globals, true);

		for(GtkUIControl* nativeControl : liveDevice->GetControls())
		{
			GtkWidget* widget = nativeControl->GetWidget();

			gtk_box_pack_start(GTK_BOX(globals.mParent), widget, false, false, 5); // previously we used grid, which assumed spacing 0
		}
	}
}

static void CreatePage_Grid(const GtkGlobals& globals, const std::vector<LiveDevice*>& liveDevices)
{
	GtkWidget* grid = gtk_grid_new();
	gtk_container_add(GTK_CONTAINER(globals.mParent), grid);

	int row[Device::MaxColumns]; // row number for each of the columns
	memset(row, 0, sizeof(row));

	for(LiveDevice* liveDevice : liveDevices)
	{
		Device* device = liveDevice->GetDevice();

		int colIdx = device->mColumn;
		int rowIdx = row[colIdx];
		liveDevice->CreateUI(globals, false);

		// each column in the .ini is actually two columns of grid; button + slider (slider is optional)
		std::vector<GtkUIControl*>& controls = liveDevice->GetControls();
		for(int x = 0; x < std::min(controls.size(), (size_t)2); ++x)
		{
			if (GtkUIControl* nativeControl = controls[x])
			{
				GtkWidget* widget = nativeControl->GetWidget();

				gtk_grid_attach(GTK_GRID(grid), widget, colIdx * Device::MaxColumns + x, rowIdx, 1, 1);
			}
		}

		row[colIdx]++;
	}
}

static void CreatePage_MPD(const GtkGlobals& globals, const std::vector<LiveDevice*>& liveDevices)
{
	for(LiveDevice* liveDevice : liveDevices)
	{
		liveDevice->CreateUI(globals, false);

		std::vector<GtkUIControl*>& controls = liveDevice->GetControls();
		/*const int spacing = 0;*/

		if (GtkWidget* vertical = /*gtk_box_new(GTK_ORIENTATION_VERTICAL, 0)*/controls[MPDMainSource::Ctrl_Vertical]->GetWidget())
		{
			// first row: track details text
			GtkWidget* row;
			if (row = /*gtk_box_new(GTK_ORIENTATION_HORIZONTAL, spacing)*/controls[MPDMainSource::Ctrl_TopRow]->GetWidget())
			{
				/*const int PrePostLabelWidth = 80;*/

				#if 0
				for(int i = MPDMainSource::Ctrl_LabelPre; i <= MPDMainSource::Ctrl_LabelPost; ++i)
				{
					GtkWidget* widget = controls[i]->GetWidget();
					bool isMain = (i == MPDMainSource::Ctrl_LabelMain);

					if (isMain)
					{
						gtk_label_set_ellipsize(GTK_LABEL(widget), PANGO_ELLIPSIZE_START);
						gtk_widget_set_hexpand(widget, false);
					}
					else
					{
						/*gtk_widget_set_size_request(widget, PrePostLabelWidth, -1);*/
					}

					/*gtk_box_pack_start(GTK_BOX(row), widget, isMain, isMain, 5);*/
				}
				#endif

				/*gtk_container_add(GTK_CONTAINER(vertical), row);*/
			}

			// second row: seek & toolbar
			if (row = /*gtk_box_new(GTK_ORIENTATION_HORIZONTAL, spacing)*/controls[MPDMainSource::Ctrl_BotRow]->GetWidget())
			{
				#if 0
				// seek bar
				GtkWidget* trackPos = controls[MPDMainSource::Ctrl_SeekBar]->GetWidget();
				gtk_scale_set_draw_value(GTK_SCALE(trackPos), false);

				if (GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(trackPos)))
					gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(globals.mProvider), GTK_STYLE_PROVIDER_PRIORITY_USER);
				#endif

				/*gtk_box_pack_start(GTK_BOX(row), trackPos, true, true, 5);*/

				#if 0
				// controls (originally used to use toolbar, which tbh looked much nicer - no gaps, pressed state is cleaner)
				const int ControlSize = 60;
				/*const int ControlGap  = 2;*/
				for(int i = MPDMainSource::Ctrl_ButtonPrev; i <= MPDMainSource::Ctrl_ButtonNext; ++i)
				{
					GtkWidget* widget = controls[i]->GetWidget();

					gtk_widget_set_size_request(widget, ControlSize, ControlSize);

					/*gtk_box_pack_start(GTK_BOX(row), widget, false, false, ControlGap);*/
				}
				#endif

				// add row to parent
				/*gtk_container_add(GTK_CONTAINER(vertical), row);*/
			}

			gtk_box_pack_start(GTK_BOX(globals.mParent), vertical, true, true, 0); // this 'fill's the bulk of the space
		}
	}
}

enum class EPageLayout
{
	Default,
	Gutter,
	MPD,
};

static void InitLiveDevicesForPage(GtkWidget* box, GtkCssProvider* provider, const Page& page, EPageLayout pageLayout)
{
	GtkGlobals globals;
	globals.mParent = box;
	globals.mProvider = provider;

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
	case EPageLayout::MPD:
		CreatePage_MPD(globals, pageDevices);
		break;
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
	GtkCssProvider* mProvider = nullptr;
	Sidebar* mSidebar = nullptr;
} gApplicatonState;

static void GtkActivate(GtkApplication* app, gpointer user_data)
{
	printf("GtkActivate\n");

	// create window to fill workspace
	GdkRectangle workarea = {0};
	GdkMonitor* monitor = gdk_display_get_primary_monitor(gdk_display_get_default());
	if (monitor)
		gdk_monitor_get_workarea(monitor, &workarea);

	// for pc development, clamp sizes to what i see on pi
	workarea.width = std::min(workarea.width, 800);
	workarea.height = std::min(workarea.height, 444);

	#ifdef DEBUG_NARROW_WINDOW
	workarea.width -= 400;
	#endif

	GtkWidget* window = gtk_application_window_new(app);
	gtk_window_set_title(GTK_WINDOW(window), WindowTitle);
	gtk_window_set_default_size(GTK_WINDOW(window), workarea.width, workarea.height);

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

		for(const Page& page : Page::gPages)
		{
			ActivatePage(window, stack, *gApplicatonState.mSidebar, gApplicatonState.mProvider, page);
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

	// add lower mp3 player
	if (GtkWidget* bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		const int gutterPass = 1; // gutter first (useful for debugging screen saver, as is easier to keep onscreen with console window)

		for(int pass = 0; pass < 2; ++pass)
		{
			if (pass == gutterPass)
			{
				// add gutter controls
				if (const Page* page = Page::Static_Find("_gutter"))
					InitLiveDevicesForPage(bottom, gApplicatonState.mProvider, *page, EPageLayout::Gutter);
			}
			else
			{
				if (const Page* page = Page::Static_Find("_mpd"))
					InitLiveDevicesForPage(bottom, gApplicatonState.mProvider, *page, EPageLayout::MPD);
			}
		}

		// add ourselves to vbox
		gtk_box_pack_start(GTK_BOX(vbox), bottom, false, false, 0);
	}

	// show
	gtk_widget_show_all(window);

	// hide ;)
	LiveDevice::Static_PostCreate();

	// add tick
	gTimerHandle = g_timeout_add_seconds(1, GtkTimerUpdate, nullptr);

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

	if (gClockLabel)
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
	//MJPEG::Static_Test(MJPEG::HostInfo("192.168.86.204", 8081));

	#if 0
	//bool active = ScreenSaver::Static_IsActive();
	//printf("active=%d\n", active);
	ScreenSaver::Static_Activate();
	return 0;
	#endif

	int status = 0;
	{
		ConfigFile config("gtkha.ini");
		Worker gWorker; // exposes several static functions

		gLaggedScreenSaver.Init();
		LiveDevice::Static_Init();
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
	}

	// run this after Worker has gone out of scope, as it may read PropertyData/Defs
	LiveDevice::Static_CleanUp();
	FreeSources();

	return status;
}
