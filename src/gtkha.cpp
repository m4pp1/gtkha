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
#include "Util/MJPEG.h"
#include "Util/atoi_safe.h"
#include "Util/DirIter.h"
#include "Loader/Main.h"
#include "Device/Refresh.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Property/PropertyBinding.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"
#include "Message/MessageDebug.h"
#include "Message/MessageWorker.h"
#include "UI/GTK/GTKUIMain.h"
#include "UI/GTK/GTKUIControl.h"
#include "UnitTests.h"


#define DEBUG_MEMORY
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
ScreenSaverModule* gScreenSaverModule = nullptr;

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
//
//

void HookModules()
{
	gScreenSaverModule = ModuleRegistry::Static_Find<ScreenSaverModule>();
	if (gScreenSaverModule)
		gScreenSaverModule->SetOnScreenSaverBlankedState(InputEater::SetBlanked);
}

//
//
//

struct GtkState
{
	GtkApplication* mApp = nullptr;
	GtkWindow* mWindow = nullptr;
	GtkCssProvider* mProvider = nullptr;
} gApplicatonState;

constexpr guint gTimerIntervalS = 1;
constexpr bool  gTimerDebugExceedTimer = false;
constexpr bool  gTimerSpam = false;
constexpr bool  gTimerWarn = true; // imo you'd be mad to turn this off

static void GtkActivate(GtkApplication* app, gpointer user_data)
{
	UIMain* uiMain = (UIMain*)user_data;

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

	// create main layout
	GtkUIFactoryState state;
	state.mProvider = gApplicatonState.mProvider;
	uiMain->GetFactory()->SetState(state);

	UIControl* rootControl = Main_Populate(uiMain);
	{
		GtkUIControl* gtkRoot = (GtkUIControl*)rootControl->mImpl; // possibly use some kind of helper
		GtkWidget* rootWidget = gtkRoot->GetWidget();

		gtk_box_pack_start(GTK_BOX(vbox), rootWidget, true, true, 0);
	}

	// show
	gtk_widget_show_all(window);

	// hide ;)
	DeviceLayoutNode::Static_PostCreate();

	// add tick
#ifdef MANUAL_REQUEUE_TIMER
	gTimerHandle = g_timeout_add_once(gIntervalMS, GtkTimerUpdate, nullptr);
#else	
	gTimerHandle = g_timeout_add_seconds(gTimerIntervalS, GtkTimerUpdate, nullptr);
#endif

	//
	InitMainWindowState initMainWindowState;
	initMainWindowState.mWindow = gApplicatonState.mWindow;

	ModuleRegistry::Static_InitMainWindow(initMainWindowState);//ScreenSaver::Static_Init(gApplicatonState.mWindow);

	// pass vbox, rather than window ('window' causes slow animation)
	InputEater::Init(vbox, width, height, fullscreen);

	printf("end of GtkActivate\n");
}

void GtkShutdown()
{
	printf("shutdown\n");

#if 1 // tried killining: we've reached GtkShutdown() before leaving g_application_run() and then crash inside my gtk code inside GtktimerUpdate(). i could see gTimerHandle then, so potentially this broke it
	g_object_unref(gApplicatonState.mProvider);
#endif

	InputEater::Done();
	gTimerHandle = 0;
}

//
//
//

TIMER_FUNCTION_RETURN_TYPE GtkTimerUpdate(gpointer data)
{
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
		g_application_quit(G_APPLICATION(gApplicatonState.mApp));
		return false;
		#endif

		#ifdef DEBUG_MEMORY
		#else
		if (MessageLoggingEnabled)
			printf("Msg: Timer %d\n", gTimerHandle);
		#endif

		// tick modules before ui on the rationale that ui might want to read things acquired in the module tick
		// which seems more useful than modules wanting to read from ui state
		ModuleRegistry::Static_Tick();

		#ifdef DEBUG_NO_REFRESH
		#else
		if (bool applyRefresh = RefreshHandler::Static_Tick(deltaTimeS))
		{
		}
		#endif

		Main_Tick();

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
	}

	#ifdef MANUAL_REQUEUE_TIMER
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
		RefreshHandler::Debug_OnlyStateChangeLogging = MessageLoggingEnabled;
		RefreshHandler::Debug_OnlyQueueLogging = gTimerSpam;
		RefreshHandler refresh;
		UIMain* uiMain = CreateUIMain();

		AddModules(modulesConfig, gTransientConfig, secretsConfig);
		HookModules();
		Main_UIInit(uiMain);
		AddSources(secretsConfig, modulesConfig);

		for(int i = 1; i < argc; ++i)
			if (!strcmp(argv[i], "-list"))
			{
				ListDevicesFromPopulate();
				return 0;
			}

		CreateDevicesAndUI(DataPath, refresh);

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
		g_signal_connect(app, "activate", G_CALLBACK(GtkActivate), uiMain);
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

		// stop worker threads
		refresh.Static_StopWorkers();

		// run remaining cleanup
		Main_FreeLayout();
		DeviceLayoutNode::Static_CleanUp();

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
