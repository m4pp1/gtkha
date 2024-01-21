// to build, needs apt packages:
// - build-essential: for gcc etc
// - gtk:	libgtk-3-dev 
// - curl: libcurl4-openssl-dev (since i use openssl)
// - alsa: libasound2-dev
// - mpd:	libmpdclient-dev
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

//#define DEBUG_NARROW_WINDOW

const char* WindowTitle = "Another Home Assistant";

ConfigFile gConfig("gtkha.ini");
Curl gCurl;
std::vector<Source*> gSources;
std::vector<Reader*> gReaders;
MPD gMPD;
Chooser gChooser(gMPD);
GtkWidget* gClockLabel;

//
//
//

void AddSources() // TODO: AndReaders, or whatever common base we decide on
{
	Page::Static_Init(gConfig);

	gSources.push_back(new HueSource(gConfig));
	gSources.push_back(new NestSource(gConfig));
	gSources.push_back(new AlsaSource(gConfig));
	gSources.push_back(new MPDSource(gConfig, gMPD));

	gReaders.push_back(new Toggles);
	gReaders.push_back(new Buttons);
}

void ListDevices()
{
	JsonBuf jsonBuf;
	WorkerData workerData(jsonBuf, gCurl);

	for(Source* source : gSources)
	{
		std::vector<Device*> devices;
		source->Worker_Populate(workerData, devices);

		for(Device* device : devices)
		{
			printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
				device->mIDInt, device->mIniID.c_str(), device->mSourceID.c_str(), device->mPrettyName.c_str(), 
				device->mEnabled, device->mValue);
		}
	}
	return;
}

void InitEnabledDevices() // TODO: "enabled devices" are now referred to as "ui devices"
{
	std::vector<Device*> allDevices;
	int badID = 100;

	// Source-based devices
	for(Source* source : gSources)
		source->CreateDevicesFromConfig(gConfig, allDevices);
	gRefreshHandler.mSources = &gSources;

	// Reader-based devices
	for(Reader* reader : gReaders)
	{
		std::vector<Device*> devices;
		reader->CreateDevicesFromConfig(gConfig, devices);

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

		// TODO: most params can be read directly from Device now
		UIDevice::Static_AddUninitDevice(device, device->mPrettyName, device->mPage);
	}
}

//
//
//

static gboolean timer_update(gpointer data)
{
	#ifdef MESSAGE_DEBUG
	printf("timer\n");
	#endif

	if (bool applyRefresh = gRefreshHandler.Tick())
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

//
//
//

static GtkCssProvider* activate_loadcss()
{
	const char* css = "scale slider { min-width: 40px; min-height: 40px; }";
	GtkCssProvider* provider = gtk_css_provider_new();//gtk_css_provider_load_from_path(provider, "gtktut01.css", NULL);
	gboolean ok = gtk_css_provider_load_from_data(provider, css, strlen(css), nullptr);
	return provider;
}

static void init_uidevices_for_page(GtkWidget* box, GtkCssProvider* provider, const Page& page, bool gutterMode)
{
	GtkWidget* grid = gtk_grid_new();
	gtk_container_add(GTK_CONTAINER(box), grid);

	UIDevice::Static_CreateUIForPage(grid, provider, &page, gutterMode);
}

gboolean key_pressed(GtkWidget* self, GdkEventKey* event, gpointer user_data)
{
	//printf("key pressed: %s %x (%d)\n", event->string, event->keyval, event->hardware_keycode);

	switch(event->keyval)
	{
	case GDK_KEY_AudioPause:
	case GDK_KEY_AudioPlay:
		gMPD.TogglePause();
		break;
	}

	return false;
}

static void activate_page(GtkWidget* window, GtkWidget* stack, GtkCssProvider* provider, const Page& page)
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
	GtkCssProvider* provider = activate_loadcss();

	// body

	// sidebar: https://codebrowser.dev/gtk/gtk/demos/gtk-demo/sidebar.c.html
	// create outer vertical box
	GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	gtk_container_add(GTK_CONTAINER(window), vbox);

	// create upper area (page selection and page body)
	{
		// page selector
		GtkWidget* sidebar = gtk_stack_sidebar_new();
		assert(sidebar);

		#if 0
		gtk_widget_set_size_request(sidebar, 200, -1);
		#elif 0 // #bigbutton: feels like something like this should work
						// see also https://generatepress.com/forums/topic/change-size-of-buttons-in-sidebar/
		{
			const char* css = "label { min-width: 200px; min-height: 50px }";
			//const char* css = "button { min-width: 200px; min-height: 50px }";
			//const char* css = "button { padding: 5px 10px; }";
			GtkCssProvider* provider = gtk_css_provider_new();
			if (gtk_css_provider_load_from_data(provider, css, strlen(css), nullptr))
			{
				GtkStyleContext* context = gtk_widget_get_style_context(sidebar);
				gtk_style_context_add_provider(
					context, 
					GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
			}
			else
			{
				printf("failed creating sidebar provider\n");
				assert(false);
			}
		}
		#endif

		// afaics one uber high page which the sidebar scrolls to individual pages of
		GtkWidget* stack = gtk_stack_new();
		assert(stack);
		gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);
		gtk_stack_sidebar_set_stack(GTK_STACK_SIDEBAR(sidebar), GTK_STACK(stack));

		for(const Page& page : Page::gPages)
		{
			activate_page(window, stack, provider, page);
		}

		if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
		{
			// add things to hbox
			gtk_box_pack_start(GTK_BOX(hbox), sidebar, false, false, 0);
			gtk_box_pack_start(GTK_BOX(hbox), stack, true, true, 0); // consume all remaining space

			// add the hbox to the vbox (expanded to max remaining size and filling)
			gtk_box_pack_start(GTK_BOX(vbox), hbox, true, true, 0);
		}

		// walk: https://stackoverflow.com/questions/5401327/finding-children-of-a-gtkwidget
		#if 1 // #bigbutton: this is horrific, but it does work (set sidebar button size; wider and taller)
		struct Helper
		{
			static void Walk(int indent, GtkWidget* parent)
			{
				const char* name = gtk_widget_get_name(parent);
				#if 0
				for(int i = 0; i < indent; ++i)
					printf(" ");
				printf("walking %s\n", name);
				#endif
				if (GTK_IS_CONTAINER(parent))
				{
					GList* children = gtk_container_get_children(GTK_CONTAINER(parent));
					while(children)
					{
						Walk(indent + 1, GTK_WIDGET(children->data));

						children = children->next;
					}
				}
				if (!strcmp(name, "GtkLabel"))
				{
					gtk_widget_set_size_request(parent, 100, 50);
				}
			}
		};
		Helper::Walk(0, sidebar);
		#endif
	}

	// add separator between areas
	GtkWidget* separator = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
	gtk_box_pack_start(GTK_BOX(vbox), separator, false, false, 0);

	// add lower mp3 player
	if (GtkWidget* bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		// mp3 player historically sits in a vbox beneath bottom
		if (GtkWidget* mpd = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0))
		{
			gMPD.Attach(window, mpd, provider);
			gtk_box_pack_start(GTK_BOX(bottom), mpd, true, true, 0); // this 'fill's the bulk of the space
		}

		// add gutter controls
		if (const Page* page = Page::Static_Find("_gutter"))
			init_uidevices_for_page(bottom, provider, *page, true);

		// add ourselves to vbox
		gtk_box_pack_start(GTK_BOX(vbox), bottom, false, false, 0);
	}

	// show
	gtk_widget_show_all(window);

	// add tick
	g_timeout_add_seconds(1, timer_update, nullptr);

	printf("end of activate\n");
}

//
//
//

int main (int argc,char** argv)
{
	Worker gWorker;
	int status = 0;

	AddSources();
	InitEnabledDevices();

	for(int i = 1; i < argc; ++i)
		if (!strcmp(argv[i], "-list"))
		{
				ListDevices();
				return 0;
		}

#if 0
	//CurlDemo();
	//DecodeLights();
	//DecodeNests();
	//TestMPD();
#else
	GApplicationFlags flags;
	#if GLIB_CHECK_VERSION(2, 74, 0)
		flags = G_APPLICATION_DEFAULT_FLAGS;
	#else
		flags = G_APPLICATION_FLAGS_NONE;
	#endif

	GtkApplication *app = gtk_application_new ("org.gtk.example", flags);

	g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);

	status = g_application_run (G_APPLICATION (app), argc, argv);
	printf("g_application_run() returned %d\n", status);
	g_object_unref (app);
#endif

	UIDevice::Static_CleanUp();
	return status;
}
