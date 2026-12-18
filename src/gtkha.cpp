// gtkha (c) m4pp1@msn.com
// - see build.sh for initial setup, build dependencies etc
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
#include "Util/Config/ModulesReader.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Config/TransientData.h"
#include "Util/MJPEG.h"
#include "Util/atoi_safe.h"
#include "Util/Profile.h"
#include "Device/SourceMain.h"
#include "Refresh/Refresh.h"
#include "Layout/Layout.h"
#include "Layout/Node/Device/DeviceLayoutNode.h"
#include "Layout/Node/UI/Control/TreeViewUILayoutNode.h" // PROFILE_ABSTRACTION_BREAK: node lookup
#include "Property/PropertyBinding.h"
#include "Modules/Module.h"
#include "Message/MessageDebug.h"
#include "Message/MessageWorker.h"
#include "UI/GTK/GTKUIMain.h"
#include "UI/GTK/GTKUIControl.h"
#include "Util/Exec.h"
#include "UnitTests.h"


//#define DEBUG_MEMORY
//#define DEBUG_QUIT_FROM_TIMER
//#define DEBUG_NO_REFRESH
//#define DEBUG_NARROW_WINDOW

//#define USE_UNIT_TESTS
//#define QUIT_AFTER_N_TICKS

#define MANUAL_REQUEUE_TIMER // experimental: smoother webcam, but noticably increases load and random shutdown crash in gtk. our tick is ~3ms atow on pi5

const char* WindowTitle = "Another Home Assistant";
const char* DataPath = "data"; // note: at time of writing hue.py also needs this path to fetch secrets

TransientConfig gTransientConfig;
int gTimerHandle;

#ifdef MANUAL_REQUEUE_TIMER
guint gIntervalMS = 50; // 50 = 20x per second, 1000 = 1x per second
#define TIMER_FUNCTION_RETURN_TYPE void
#else
#define TIMER_FUNCTION_RETURN_TYPE gboolean
#endif
TIMER_FUNCTION_RETURN_TYPE GtkTimerUpdate(gpointer data);

gboolean GtkKeyPressed(GtkWidget* self, GdkEventKey* event, gpointer user_data);

//
//
//

struct GtkState
{
	UIMain* mUIMain = nullptr;
	GtkApplication* mApp = nullptr;
	GtkWindow* mWindow = nullptr;
	GtkCssProvider* mProvider = nullptr;
	ConfigFile* mThemeConfig = nullptr;
	bool mWindowed = false;
} gApplicationState;

constexpr guint gTimerIntervalS = 1;
constexpr bool  gTimerDebugExceedTimer = false;
constexpr bool  gProfileSpam = false; // our own profiling: to tty
constexpr bool  gProfileOSD = true; // our own profiling: to window
constexpr bool  gTimerSpam = false; // show how frequently we are updated (to debug how stable 'everything else' is)
constexpr bool  gTimerWarn = true; // imo you'd be mad to turn this off

static void GtkWindowDestroyed(GtkWidget* self, gpointer user_data);

static void GtkActivate(GtkApplication* app, gpointer user_data)
{
	UIMain* uiMain = (UIMain*)user_data;

	printf("GtkActivate\n");
	uiMain->DebugLogBackend();

	// match pi dimensions for testing
	int width = 800, height = 444;
	bool fullscreen = false;

	#if 0 // #labwc-touch: confirms that gtk can see a touch device from wayland
	{
		// dump devices of all types
		GdkDisplay* display = gdk_display_get_default();
		GdkDeviceManager* deviceManger = gdk_display_get_device_manager(display);
		for(int type = 0; type <= GDK_DEVICE_TYPE_FLOATING; ++type)
		{
			GList* deviceList = gdk_device_manager_list_devices(deviceManger, (GdkDeviceType)type);
			for(GList* item = deviceList; item; item = item->next)
			{
				GdkDevice* device = (GdkDevice*)item->data;
				const gchar* name = gdk_device_get_name(device);
				printf("%d:%s\n", type, name);
			}
			g_list_free(deviceList);
		}
	}
	#endif

	// apply theme config
	// - desktop themes
	//   - GTK_THEME env works for main theming, and applies under both x11 and wayland backends
	// - icon themes
	//   - under wayland via gsettings (see THEME.md), but those settings are not used under x11 backend
	//   - "~/.config/gtk-3.0/settings.ini" also seemed to be ignored under x11 backend
	//   - we can see some theme loading if we run via strace, but not where the theme is chosen from
	//   - with GTK_DEBUG=interactive env, on the 'visual' tab we can see "Icon Theme" (and change it)
	//     this hits in the gtk source and leads us back to "gtk-icon-theme-name"
	//     - gdk/wayland/gdkscreen-wayland.c reads it from org.gnome.desktop.interface
	//     - gdk/x11/gdksettings.c reads it from "Net/IconThemeName" which can seemingly 
	//       be configured with xfconf-query, but pi doesn't seem to have any values set
	//   - a simpler approach seem to just write to the gtk settings directly, as follows:
	assert(gApplicationState.mThemeConfig);
	if (const ConfigFileSection* themeConfig = gApplicationState.mThemeConfig->GetSection("theme"))
	{
		GtkSettings* settings = gtk_settings_get_default();

		if (const char* theme = themeConfig->GetValue("Theme"))
			g_object_set(settings, "gtk-theme-name", theme, nullptr);

		if (const char* theme = themeConfig->GetValue("IconTheme"))
			g_object_set(settings, "gtk-icon-theme-name", theme, nullptr);

		// CursorTheme -> "gtk-cursor-theme-name" ?
	}
	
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

	/*if (monitor)
	{
		GdkRectangle rect;
		gdk_monitor_get_geometry(monitor, &rect);

		if (rect.width == 800 && rect.height == 480)
			fullscreen = true;
	}*/
	if (!gApplicationState.mWindowed)
		fullscreen = true;

	// force wake the display, this has dual benefits for starting up when blanked
	// bugs:
	// - the first 'touch' to unblank never worked anyway, and we had to wait for it
	//   to blank before touch would wake the display
	// - maximize doesn't work properly and positions the window in a weird place,
	//   despite gtk thinking the window is maximized (afaics due to labwc fakery)
	// implementation:
	// - !ss_unblanknow here now can work, but doesn't reliably
	// - this is probably a bit screen-saver specific, but avoids having it in each
	system("wlopm --on \\*");

	#ifdef DEBUG_NARROW_WINDOW
	width -= 400;
	#endif

	GtkWidget* window = gtk_application_window_new(app);
	gApplicationState.mWindow = GTK_WINDOW(window);
	gtk_window_set_title(GTK_WINDOW(window), WindowTitle);
	if (fullscreen)
		gtk_window_maximize(GTK_WINDOW(window));
	else
		gtk_window_set_default_size(GTK_WINDOW(window), width, height);

    g_signal_connect(G_OBJECT(window), "destroy", G_CALLBACK(GtkWindowDestroyed), NULL);

	g_signal_connect(G_OBJECT(window), "key_press_event", G_CALLBACK(GtkKeyPressed), NULL);

	// global css
	{
		const char* css = "scale slider { min-width: 40px; min-height: 40px; }";
		gApplicationState.mProvider = gtk_css_provider_new();//gtk_css_provider_load_from_path(provider, "gtktut01.css", NULL);
		gboolean ok = gtk_css_provider_load_from_data(gApplicationState.mProvider, css, strlen(css), nullptr);
	}

	// create outer vertical box
	GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	gtk_container_add(GTK_CONTAINER(window), vbox);

	// create main layout
	GtkUIFactoryState state;
	state.mProvider = gApplicationState.mProvider;
	uiMain->GetFactory()->SetState(state);

	UIControl* rootControl = Layout_Populate(uiMain);
	{
		GtkUIControl* gtkRoot = (GtkUIControl*)rootControl->mImpl; // possibly use some kind of helper
		GtkWidget* rootWidget = gtkRoot->GetWidget();

		gtk_box_pack_start(GTK_BOX(vbox), rootWidget, true, true, 0);
	}
	Layout_PostAttach();

	// show
	// - beware: this will set everything visible, so stomps on anything we've set UIControl::mVisible in CreateControls
	// - probably it would make more sense to instead install some callback so created controls automatically default to visible
	//   so this call is unnecessary
	// - failing that we could run a Main_Tick() here which would be a tolerable approximation, 
	//   ie. it would apply current UIControls state in both DeviceLayoutNode and UILayoutNodes
	// - at the time of writing the only thing we'd potentially need to hide is the Hue/Script's slider visibility
	//   for devices which don't have brightness - which don't know until a refresh anyway
	gtk_widget_show_all(window);

	// add tick
#ifdef MANUAL_REQUEUE_TIMER
	gTimerHandle = g_timeout_add_once(gIntervalMS, GtkTimerUpdate, nullptr);
#else	
	gTimerHandle = g_timeout_add_seconds(gTimerIntervalS, GtkTimerUpdate, nullptr);
#endif

	//
	uiMain->SetMainWindow(gApplicationState.mWindow);
	Exec::Init(uiMain);

	//
	InitMainWindowState initMainWindowState;
	initMainWindowState.mUIMain = uiMain;
	initMainWindowState.mWindow = gApplicationState.mWindow;
	initMainWindowState.mVBox = vbox; // pass vbox, rather than window ('window' causes slow 'animation' of show/hide)
	initMainWindowState.mWidth = width;
	initMainWindowState.mHeight = height;
	initMainWindowState.mFullScreen = fullscreen;

	ModuleRegistry::Static_InitMainWindow(initMainWindowState);//ScreenSaver::Static_Init(gApplicationState.mWindow);

	// PROFILE_ABSTRACTION_BREAK: hackery to set up the gtk profile window
	if (gProfileOSD)
	{
		TreeViewUILayoutNode* treeViewLayoutNode = (TreeViewUILayoutNode*)Layout_Search("profiletreeview");
		assert(treeViewLayoutNode);
		UITreeView* treeViewControl = treeViewLayoutNode->GetTreeViewControl();
		GtkWidget* treeViewWidget = uiMain->HackGetWidget(treeViewControl);
		RefreshHandler::Static_ProfilerInit(treeViewWidget);
	}

	printf("end of GtkActivate\n");
}

void GtkWindowDestroyed(GtkWidget* self, gpointer user_data)
{
	printf("shutdown\n");

	ModuleRegistry::Static_DestroyMainWindow();
	gTimerHandle = 0;
}

//
//
//

TIMER_FUNCTION_RETURN_TYPE GtkTimerUpdate(gpointer data)
{
	ProfileBlock profile("=> GtkTimerUpdate", gProfileSpam ? 0 : ProfileBlock::Flag_Mute);
	bool continueTimer = true;

	if (!gTimerHandle)
	{
		// ideally, shutdown() would remove the timer established with g_timeout_add_seconds() instead
		printf("timer event after shutdown\n");
		continueTimer = false;
	}
	else
	{
		static gint64 lastTimeUS = g_get_monotonic_time();
		gint64 startTimeUs = g_get_monotonic_time();

		gint64 deltaTimeUs = startTimeUs - lastTimeUS;
		lastTimeUS = startTimeUs;

		#ifdef MANUAL_REQUEUE_TIMER
		float deltaTimeMS = (float)deltaTimeUs / 1000.0f;
		float deltaTimeS = deltaTimeMS / 1000.0f;
		if (gTimerSpam)
			printf("deltaTimeMS=%.02f\n", deltaTimeMS);
		#else // above calc sometimes comes in very slightly under 1 second, so we don't update on those ticks
		float deltaTimeS = 1.0f;
		#endif

		#ifdef DEBUG_QUIT_FROM_TIMER
		g_application_quit(G_APPLICATION(gApplicationState.mApp));
		return false;
		#endif

		#ifdef DEBUG_MEMORY
		#else
		if (MessageLoggingEnabled)
			printf("Msg: Timer %d\n", gTimerHandle);
		#endif

		#ifdef DEBUG_NO_REFRESH
		#else
		if (bool applyRefresh = RefreshHandler::Static_Tick(deltaTimeS))
		{
		}
		#endif

		Layout_Tick();
		gApplicationState.mUIMain->Tick();

		#ifdef DEBUG_MEMORY
		{
			bool dump = true;
			#ifdef MANUAL_REQUEUE_TIMER
			static float timeSinceMemLog = 0;
			timeSinceMemLog += deltaTimeS;
			if (timeSinceMemLog >= 1.0f && !gTimerSpam)
				timeSinceMemLog -= 1.0f;
			else
				dump = false;
			#endif

			if (dump)
			{
				rusage r_usage;
				getrusage(RUSAGE_SELF,&r_usage);
				printf("Memory usage: %ld kilobytes\n",r_usage.ru_maxrss); // valgrind will affect this
			}
		}
		#endif

		#if 0
		gint wx, wy, ww, wh;
		gtk_window_get_position(gApplicationState.mWindow, &wx, &wy);
		gtk_window_get_size(gApplicationState.mWindow, &ww, &wh);
		printf("window: x:%d y:%d w:%d h:%d\n", wx, wy, ww, wh);
		#endif

		gTransientConfig.Flush();

		if (gTimerDebugExceedTimer)
			sleep(1); // simulate slow updates and also reproduces the ui hang issue

		#ifdef QUIT_AFTER_N_TICKS
		static int timer = 0;
		if (++timer > 10)
			g_application_quit(G_APPLICATION(gApplicationState.mApp));
		#endif

		#ifdef MANUAL_REQUEUE_TIMER
		#else
		// check for potential ui hangs
		gint64 endTimeUs = g_get_monotonic_time();
		gint64 durationUs = endTimeUs - startTimeUs;
		gint64 durationMs = durationUs / 1000;
		float durationS = (float)durationMs / 1000.0f;
		if (gTimerSpam)
			printf("durationS:%.04f gTimerInterval:%.02f\n", durationS, (float)gTimerIntervalS);
		if (gTimerWarn && durationS >= gTimerIntervalS)
		{
			// gtk really doesn't like this!
			// feels something like it gives the app priority over servicing it's input queues and the ui stops responding, but we keep getting ticks
			printf("GtkTimerUpdate() duration (%.02f seconds) exceeded gTimerInterval (%.02f) - expect ui issues\n", durationS, (float)gTimerIntervalS);
		}
		#endif

		assert(gTimerHandle);
	}

	#ifdef MANUAL_REQUEUE_TIMER
	if (continueTimer)
		gTimerHandle = g_timeout_add_once(gIntervalMS, GtkTimerUpdate, nullptr);
	#else
	return continueTimer;
	#endif
}

//
//
//

gboolean GtkKeyPressed(GtkWidget* self, GdkEventKey* event, gpointer user_data)
{
	// event->type is always GDK_KEY_PRESS
	printf("GtkKeyPressed() type:%d window:%x send_event:%d time:%d state:%d keyval:%d length:%d string:%s hardware_keycode:%d group:%d is_modifier:%d\n",
		event->type, event->window, event->send_event, event->time, event->state, event->keyval, 
		event->length, event->string, event->hardware_keycode, event->group, event->is_modifier);

	KeyEvent keyEvent;
	keyEvent.mKeyVal = event->keyval;
	if (ModuleRegistry::Static_KeyPressed(keyEvent))
		return TRUE;

	switch(event->keyval)
	{
	case GDK_KEY_AudioPause:
	case GDK_KEY_AudioPlay:
		ModuleRegistry::Static_PauseToggled();
		//return TRUE; << swallows keys, can prevent other things consuming them
	}

	return FALSE;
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

	ConfigInit();

	int status = 0;
	{
		PropertyData_RegisterCopyFuncs();

		std::string   secretsFileName = std::string(DataPath) + "/" + "secrets.ini";
		std::string   modulesFileName = std::string(DataPath) + "/" + "modules.ini";
		std::string transientFileName = std::string(DataPath) + "/" + "transient.ini";
		std::string     themeFileName = std::string(DataPath) + "/" + "theme.ini";

		SecretsReader secretsConfig(secretsFileName.c_str());
		ModulesReader modulesConfig(modulesFileName.c_str());
		ConfigFile themeConfig(themeFileName.c_str());
		gTransientConfig.Init(transientFileName.c_str());

		gApplicationState.mThemeConfig = &themeConfig;

		#ifdef USE_UNIT_TESTS
		{
			UnitTests tests(secretsConfig, modulesConfig);
			tests.Run();
		}
		#else
		Defines::Register("profile", gProfileOSD);
		RefreshHandler::Debug_PerFrameLogging = gProfileSpam;
		RefreshHandler::Debug_OnlyStateChangeLogging = MessageLoggingEnabled;
		RefreshHandler::Debug_OnlyQueueLogging = gTimerSpam;
		RefreshHandler refresh;
		UIMain* uiMain = CreateUIMain();

		Modules_Init(modulesConfig, gTransientConfig, secretsConfig, refresh);
		Layout_UIInit(uiMain);
		AddSources(secretsConfig, modulesConfig);

		enum class Mode
		{
			Normal,
			List
		} mode = Mode::Normal;

		std::vector<char*> gtkArgs;
		for(int i = 1; i < argc; ++i)
			if (!strcmp(argv[i], "-list"))
				mode = Mode::List;
			else if (!strcmp(argv[i], "-windowed"))
				gApplicationState.mWindowed = true; // mainly for developing on non-pi machines, but keeping pi for reference
			else
				gtkArgs.push_back(argv[i]);

		if (mode == Mode::List)
		{
			ListDevicesFromPopulate();
		}
		else
		{
			Layout_Load(DataPath, refresh);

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
			gApplicationState.mApp = app;
			gApplicationState.mUIMain = uiMain;
			g_signal_connect(app, "activate", G_CALLBACK(GtkActivate), uiMain);

			status = g_application_run(G_APPLICATION(app), gtkArgs.size(), gtkArgs.data());
			printf("g_application_run() returned %d\n", status);

			// afaics this isn't leaking, despite a refcount of 1
			//printf("ref = %d\n", G_OBJECT(gApplicationState.mWindow)->ref_count);
			//g_object_unref(gApplicationState.mWindow);
			//gApplicationState.mWindow = nullptr;

			if (gApplicationState.mProvider) // if GtkActivate() ran
			{
				g_object_unref(gApplicationState.mProvider);
				gApplicationState.mProvider = nullptr;
			}

			g_object_unref(app);
			gApplicationState.mApp = nullptr;
			#endif

			delete uiMain;
		}
		#endif

		// stop worker threads
		refresh.Static_StopWorkers();

		// run remaining cleanup
		Layout_Free();

		// RefreshHandler is leaving scope: unregister from it (Modules will be destructed later)
		ModuleRegistry::Static_UnregisterForTick();

		// refresh goes out of scope here
		// and validates everything has been removed
	}

	FreeSources();
	PropertyBinding::Done();
	Reflectable::Static_Done();
	ModuleRegistry::Static_Done();
	gTransientConfig.Flush();

	return status;
}
