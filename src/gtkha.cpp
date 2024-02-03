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
#include "util/jsonbuf.h"
#include "util/ConfigFile.h"
#include "device/sources/hue/hue.h"
#include "device/sources/nest/nest.h"
#include "device/sources/alsa/alsa.h"
#include "device/readers/toggles/toggles.h"
#include "device/readers/buttons/buttons.h"
#include "device/refresh.h"
#include "device/page.h"
#include "uidevice.h"
#include "worker.h"
#include "mpd/mpd.h"
#include "mpd/chooser.h"
#include "screensaver.h"
#include "gtk/gtkuicontrol.h" // for GtkGlobals

//#define DEBUG_NARROW_WINDOW

const char* WindowTitle = "Another Home Assistant";

Curl gCurl;
std::vector<Source*> gSources;
std::vector<Reader*> gReaders;
MPD gMPD;
Chooser gChooser(gMPD);
GtkWidget* gClockLabel;
int gTimerHandle;

gboolean timer_update(gpointer data);
gboolean key_pressed(GtkWidget* self, GdkEventKey* event, gpointer user_data);

//
//
//

void AddSources(const ConfigFile& config)
{
	Page::Static_Init(config);

	gSources.push_back(new HueSource(config));
	gSources.push_back(new NestSource(config));
	gSources.push_back(new AlsaSource(config));
	gSources.push_back(new MPDSource(config, gMPD));

	gReaders.push_back(new Toggles);
	gReaders.push_back(new Buttons);
}

void CreateDevicesAndUI(const ConfigFile& config)
{
	std::vector<Device*> allDevices;
	int badID = 100;

	// Source-based devices
	for(Source* source : gSources)
		source->CreateDevicesFromConfig(config, allDevices);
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

	// Create UIDevices for all Devices
	for(Device* device : allDevices)
	{
		printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
		device->mIDInt = badID++;

		UIDevice::Static_AddUninitDevice(device, device->mPrettyName, device->mPage);
	}
}

//
// GtkStackSidebar replacement
// - original is great, but it doesn't support icons and it's fiddly to set the sizes (requires child iteration to find the GtkLabel)
// - theoretically you can replace it's GtkListBoxRow's child GtkLabels, but in practice the GtkStack keeps backpointers to the widgets afaics
//   so removing them breaks it
//

typedef std::map<GtkListBoxRow*, GtkWidget*> TRowToStackChild;

static void sidebar_row_selected(GtkListBox* listbox, GtkListBoxRow* row, gpointer userData)
{
	if (TRowToStackChild* rowToStackChild = (TRowToStackChild*)userData)
	{
		GtkWidget* stack_child = (*rowToStackChild)[row];
		GtkWidget* stack = gtk_widget_get_parent(stack_child);

		gtk_stack_set_visible_child(GTK_STACK(stack), stack_child);
	}
}

GtkWidget* sidebar_create(TRowToStackChild& mapping)
{
	// sidebar normally creates GtkStackSidebar -> GtkScrolledWindow -> GtkViewport -> GtkListBoxRow[] -> GtkLabel
	// currently i don't need it to scroll, so my code will be simpler
	// scrolled listbox (and associated listbox code) in chooser.cpp
	GtkWidget* sidebar = gtk_list_box_new();

	g_signal_connect(sidebar, "row_selected", G_CALLBACK(sidebar_row_selected), &mapping);

	return sidebar;
}

void sidebar_add_row(GtkWidget* sidebar, TRowToStackChild& mapping, GtkWidget* stack, const char* pageName, const std::string& iconName)
{
	GtkWidget* stack_child = gtk_stack_get_child_by_name(GTK_STACK(stack), pageName);

	// add row
	GtkWidget* row = gtk_list_box_row_new();
	gtk_list_box_insert(GTK_LIST_BOX(sidebar), row, -1);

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
	gtk_widget_set_size_request(widget, 100, 80);

	// connect listbox row_selected to our callback, userdata is the child
	mapping.emplace(GTK_LIST_BOX_ROW(row), stack_child);
}

//
//
//

TRowToStackChild gRowToStackChild;

static void init_uidevices_for_page(GtkWidget* box, GtkCssProvider* provider, const Page& page, bool gutterMode)
{
	GtkWidget* grid = gtk_grid_new();
	gtk_container_add(GTK_CONTAINER(box), grid);

	GtkGlobals globals;
	globals.mGrid = grid;
	globals.mProvider = provider;

	UIDevice::Static_CreateUIForPage(globals, &page, gutterMode);
}

static void activate_page(GtkWidget* window, GtkWidget* stack, GtkWidget* sidebar, GtkCssProvider* provider, const Page& page)
{
	const char* pageName = page.mName.c_str();
	if (*pageName =='_')
		return; // page names starting _ will be handled elsewhere (potentially "gutter")

	printf("add page %s\n", pageName);

	// create a container
	GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	assert(vbox);

	// add contents
	init_uidevices_for_page(vbox, provider, page, false);

	if (page.mName == "Play") // TODO: filthy hardcode
		gChooser.Attach(window, vbox, provider, true);

	// add vbox to stack
	gtk_stack_add_titled(GTK_STACK(stack), vbox, pageName, pageName);

	// register with sidebar
	sidebar_add_row(sidebar, gRowToStackChild, stack, pageName, page.mIcon);
}

static void activate(GtkApplication* app, gpointer user_data)
{
	printf("activate\n");

	// create window to fill workspace
	GdkRectangle workarea = {0};
	GdkMonitor* monitor = gdk_display_get_primary_monitor(gdk_display_get_default());
	if (monitor)
		gdk_monitor_get_workarea(monitor, &workarea);
	else
		workarea.width = 800, workarea.height = 444; // from pi
	#ifdef DEBUG_NARROW_WINDOW
	workarea.width -= 400;
	#endif

	GtkWidget* window = gtk_application_window_new(app);
	gtk_window_set_title(GTK_WINDOW(window), WindowTitle);
	gtk_window_set_default_size(GTK_WINDOW(window), workarea.width, workarea.height);

	g_signal_connect(G_OBJECT(window), "key_press_event", G_CALLBACK(key_pressed), NULL);

	// css
	GtkCssProvider* provider;
	{
		const char* css = "scale slider { min-width: 40px; min-height: 40px; }";
		provider = gtk_css_provider_new();//gtk_css_provider_load_from_path(provider, "gtktut01.css", NULL);
		gboolean ok = gtk_css_provider_load_from_data(provider, css, strlen(css), nullptr);
	}

	// create outer vertical box
	GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	gtk_container_add(GTK_CONTAINER(window), vbox);

	// create upper area (page selection and page body)
	{
		GtkWidget* sidebar = sidebar_create(gRowToStackChild);

		// stack: afaics one uber high page which the sidebar scrolls to individual pages of
		GtkWidget* stack = gtk_stack_new();
		assert(stack);
		gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);

		for(const Page& page : Page::gPages)
		{
			activate_page(window, stack, sidebar, provider, page);
		}

		if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
		{
			// add things to hbox
			gtk_box_pack_start(GTK_BOX(hbox), sidebar, false, false, 0);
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
					init_uidevices_for_page(bottom, provider, *page, true);
			}
			else
			{
				// mp3 player historically sits in a vbox beneath bottom
				if (GtkWidget* mpd = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0))
				{
					gMPD.Attach(window, mpd, provider);
					gtk_box_pack_start(GTK_BOX(bottom), mpd, true, true, 0); // this 'fill's the bulk of the space
				}
			}
		}

		// add ourselves to vbox
		gtk_box_pack_start(GTK_BOX(vbox), bottom, false, false, 0);
	}

	// show
	gtk_widget_show_all(window);

	// hide ;)
	UIDevice::Static_PostCreate();

	// add tick
	gTimerHandle = g_timeout_add_seconds(1, timer_update, nullptr);

	printf("end of activate\n");
}

//
//
//

struct LaggedScreenSaver
{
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

gboolean timer_update(gpointer data)
{
	if (!gTimerHandle)
	{
		// ideally, shutdown() would remove the timer established with g_timeout_add_seconds() instead
		printf("timer event after shutdown\n");
		return false;
	}

	const bool loggingEnabled = Worker::Static_IsLoggingEnabled();

	if (loggingEnabled)
		printf("Msg: Timer %d\n", gTimerHandle);

	gLaggedScreenSaver.Tick();

	if (bool applyRefresh = gRefreshHandler.Tick(loggingEnabled))
	{
	}

	gMPD.Tick();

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

	bool continueTimer = true;
	return continueTimer;
}

void shutdown()
{
	printf("shutdown\n");
	gTimerHandle = 0;
}

//
//
//

gboolean key_pressed(GtkWidget* self, GdkEventKey* event, gpointer user_data)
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
			// TODO: not great, assumes Device is BasicDevice
			BasicDevice* basicDevice = (BasicDevice*)device;

			printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
				device->mIDInt, device->mIniID.c_str(), device->mSourceID.c_str(), device->mPrettyName.c_str(), 
				basicDevice->GetBoolProperty(BasicDevice::EPropID::Enabled),
				basicDevice->GetFloatProperty(BasicDevice::EPropID::Value));
		}
	}
	return;
}

//
//
//

int main (int argc,char** argv)
{
	#if 0
	//bool active = ScreenSaver::Static_IsActive();
	//printf("active=%d\n", active);
	ScreenSaver::Static_Activate();
	return 0;
	#endif

	ConfigFile config("gtkha.ini");
	Worker gWorker; // exposes several static functions
	int status = 0;

	UIDevice::Static_Init();
	AddSources(config);
	CreateDevicesAndUI(config);

	for(int i = 1; i < argc; ++i)
		if (!strcmp(argv[i], "-list"))
		{
			ListDevicesFromPopulate();
			return 0;
		}

	GApplicationFlags flags;
	#if GLIB_CHECK_VERSION(2, 74, 0)
	flags = G_APPLICATION_DEFAULT_FLAGS;
	#else
	flags = G_APPLICATION_FLAGS_NONE;
	#endif

	GtkApplication* app = gtk_application_new ("org.gtk.example", flags);
	g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
	g_signal_connect(app, "shutdown", G_CALLBACK(shutdown), NULL);

	status = g_application_run(G_APPLICATION(app), argc, argv);
	printf("g_application_run() returned %d\n", status);
	g_object_unref(app);

	UIDevice::Static_CleanUp();
	return status;
}
