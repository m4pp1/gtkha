// Hopefully can refactor this into something in ScreenSaver.h and have that use more DPMS methods rather than shelling out to xset
// copy DISPLAY and WAYLAND_DISPLAY settings into environment in .vscode/launch.json

#include "Modules/ScreenSaver/Wayfire/WayfireScreenSaverModule.h"
#include <gdk/gdk.h>
#include <gdk/gdkwayland.h>
#include <gdk/gdkx.h>
#include <gtk/gtk.h>
#include "Util/Exec.h"
#include "Util/Config/ConfigFile.h"

//#define USE_IDLE_INHIBIT
//#define USE_OUTPUT_POWER_MANAGEMENT // unusable: pi5 bookworm just returns .failed (see wlr-output-power-management-unstable-v1.xml failed event reasons)
//#define USE_KDE_IDLE // allows us to add custom timeouts (per swayidle) with event callbacks. since we cant trigger dpms, this doesn't seem much use

#define HORRIBLE
#ifdef HORRIBLE
	#define USE_KDE_IDLE
#endif

// spec
// - https://wayland.app/protocols/idle-inhibit-unstable-v1
// implementation reference:
// - https://github.com/Alexays/Waybar/blob/master/src/modules/idle_inhibitor.cpp
// - https://github.com/Alexays/Waybar/blob/master/src/client.cpp#L26
// - https://github.com/Alexays/Waybar/blob/master/include/client.hpp
// stolen header
// - https://raw.githubusercontent.com/go-gl/glfw/master/v3.2/glfw/glfw/src/wayland-idle-inhibit-unstable-v1-client-protocol.h
// - it looks like it can be generated with "wayland-scanner++" from apt, providing you have the appopriate xml
//   which is presumably what wlr-dpms does
#include "Modules/ScreenSaver/Wayfire/API/idle-inhibit-unstable-v1.h"

#ifdef USE_OUTPUT_POWER_MANAGEMENT
#include "Modules/ScreenSaver/Wayfire/API/wlr-output-power-management-unstable-v1.h"
#endif

#ifdef USE_KDE_IDLE
// examples
// - https://github.com/swaywm/wlroots/blob/master/examples/idle.c
// - https://codeberg.org/dnkl/fnott/src/branch/master/wayland.c
// this has been replaced by ext_idle_notification_v1, but pi doesn't support that yet
// we can see this similar functionality in 
// - https://github.com/lilydjwg/dpms-off (rust)
// - older versions support the older protocol
// - the timeout 'before' comes in on the commandline in ms
#include "Modules/ScreenSaver/Wayfire/API/org_kde_kwin_idle_timeout.h"
#endif

namespace Wayland
{
	void SimulateUserActivity(bool instant);
}

#ifdef HORRIBLE
namespace Horrible
{
	bool FileExists(const std::string& filename)
	{
		if (FILE* fin = fopen(filename.c_str(), "rt"))
		{
			fclose(fin);
			return true;
		}

		return false;
	}

	bool FileRead(const std::string& filename, std::vector<std::string>& lines)
	{
		if (FILE* fin = fopen(filename.c_str(), "rt"))
		{
			char buf[512];
			while(fgets(buf, sizeof(buf), fin))
				lines.push_back(std::string(buf));
			fclose(fin);
			return true;
		}

		return false;
	}

	bool FileWrite(const std::string& filename, const std::vector<std::string>& lines)
	{
		if (FILE* fout = fopen(filename.c_str(), "wt"))
		{
			for(const std::string& line : lines)
				fprintf(fout, "%s", line.c_str());
			fclose(fout);
			return true;
		}
		return false;
	}

	void SetWayfireDPMS(const int value)
	{
		std::string homeDir = getenv("HOME");
		std::string newIni = homeDir + "/.config/wayfire.ini";
		std::string oldIni = homeDir + "/.config/wayfire.bak";
		std::vector<std::string> lines;

		if (FileRead(newIni, lines))
		{
			// only write .bak if it doesn't exist, reduces chances of us trashing it
			bool ok = true;
			if (FileExists(oldIni))
				ok = true;
			else
				ok = FileWrite(oldIni, lines);

			if (ok)
			{
				const char* dpms_string = "dpms_timeout";
				for(std::string& line : lines)
					if (!line.compare(0, strlen(dpms_string), dpms_string))
						line = std::string(dpms_string) + std::string(" = ") + std::to_string(value) + std::string("\n");

				FileWrite(newIni, lines);
			}
		}
	}

	bool IsWayfireDMPSEnabled()
	{
		std::string homeDir = getenv("HOME");
		std::string iniName = homeDir + "/.config/wayfire.ini";
		ConfigFile iniConf(iniName.c_str());
		bool enabled = false;

		if (const ConfigFileSection* section = iniConf.GetSection("idle"))
			if (const char* timeoutStr = section->GetValue("dpms_timeout"))
				if (atoi(timeoutStr) > 0)
					enabled = true;

		return enabled;        
	}

	int Timeout_Default  = 15;
	const int Timeout_Insta    = 1;
	const int Timeout_Disabled = 0;
	
	bool gScreenSaverEnabled = true;
	bool gRestoreTimeout = false;
	bool gBlanked = false;
	bool gFromManualWake = false;

	org_kde_kwin_idle_timeout* gDefaultTimer = nullptr;
	org_kde_kwin_idle_timeout* gInstaTimer = nullptr;

	ScreenSaverModule::OnScreenSaverBlankedState gOnScreenSaverBlankedState;

	void WriteWayfireDPMSFromGlobals()
	{
		SetWayfireDPMS(gScreenSaverEnabled ? Timeout_Default : Timeout_Disabled);
	}

	int Bang_DisableScreenSaver(const char* args, Exec::TStringArray* outStrings)
	{
		gScreenSaverEnabled = false;
		WriteWayfireDPMSFromGlobals();
		return 0;
	}

	int Bang_EnableScreenSaver(const char* args, Exec::TStringArray* outStrings)
	{
		gScreenSaverEnabled = true;
		WriteWayfireDPMSFromGlobals();
		return 0;
	}

	int Bang_IsScreenSaverEnabled(const char* args, Exec::TStringArray* outStrings)
	{
		int ret = gScreenSaverEnabled ? 0 : 1;
		return ret;
	}

	int Bang_BlankNow(const char* args, Exec::TStringArray* outStrings)
	{
		gRestoreTimeout = true;
		SetWayfireDPMS(1);
		return 0;
	}

	int Bang_UnblankNow(const char* args, Exec::TStringArray* outStrings)
	{
		if (gScreenSaverEnabled)
		{
			// give wayland a chance to generate on_resumed, to wake up InputEater
			Wayland::SimulateUserActivity(gRestoreTimeout);

			// forcing any kind of write causes screen to unblank
			WriteWayfireDPMSFromGlobals();

			// yay, more hacks
			gFromManualWake = true;
		}

		return 0;
	}

	void Init(ScreenSaverModule::OnScreenSaverBlankedState onScreenSaverBlankedState)
	{
		// read current state
		gScreenSaverEnabled = IsWayfireDMPSEnabled();
		// write it back, otherwise our Timeout_Default can become out of sync between
		// - the value we pass to: org_kde_kwin_idle_get_idle_timeout (which controls the actual blanking)
		// - value in wayfire.ini: which controls our callback
		WriteWayfireDPMSFromGlobals();

		Exec::RegisterBang("ss_is_enabled", Bang_IsScreenSaverEnabled);
		Exec::RegisterBang("ss_enable", Bang_EnableScreenSaver);
		Exec::RegisterBang("ss_disable", Bang_DisableScreenSaver);        
		Exec::RegisterBang("ss_blanknow", Bang_BlankNow);
		Exec::RegisterBang("ss_unblanknow", Bang_UnblankNow);

		gOnScreenSaverBlankedState = onScreenSaverBlankedState;
	}

	bool IsRelevantTimeout(org_kde_kwin_idle_timeout* raisedTimeout)
	{
		org_kde_kwin_idle_timeout* watchTimeout = nullptr;
		if (gScreenSaverEnabled)
			if (gRestoreTimeout)
				watchTimeout = gInstaTimer;
			else
				watchTimeout = gDefaultTimer;
		
		return (raisedTimeout == watchTimeout);
	}

	void OnIdle(org_kde_kwin_idle_timeout* raisedTimeout)
	{
		//printf("OnIdle(%p) relevant=%d\n", raisedTimeout, IsRelevantTimeout(raisedTimeout));

		if (IsRelevantTimeout(raisedTimeout))
		{
			printf("blanked\n");
			gBlanked = true;

			if (gOnScreenSaverBlankedState)
				(*gOnScreenSaverBlankedState)(true);

			if (gFromManualWake)
			{
				printf("from manual wake\n");
				gFromManualWake = false;

				// if we use "wlr-randr --output DSI-1 --off" here: the screen never comes back on again.
				// the below causes the screen to flash and is mad: but it does at least turn the display off in a recoverable way
				Bang_BlankNow(nullptr, nullptr);
			}
		}
	}

	void OnUnblanked(org_kde_kwin_idle_timeout* raisedTimeout)
	{
		//printf("OnUnblanked(%p) relevant=%d\n", raisedTimeout, IsRelevantTimeout(raisedTimeout));

		if (IsRelevantTimeout(raisedTimeout))
		{
			printf("unblanked\n");
			gBlanked = false;

			if (gOnScreenSaverBlankedState)
				(*gOnScreenSaverBlankedState)(false);

			if (gRestoreTimeout)
			{
				gRestoreTimeout = false;
				WriteWayfireDPMSFromGlobals();
			}
		}
	}
}
#endif

namespace Wayland
{
	wl_surface* surface;

	struct wl_display* display;
	struct wl_registry* registry;

	#ifdef USE_IDLE_INHIBIT
	struct State
	{
		zwp_idle_inhibit_manager_v1* idle_inhibit_manager = nullptr;
	} gState;

	zwp_idle_inhibitor_v1* idle_inhibitor = nullptr;
	#endif

	#ifdef USE_OUTPUT_POWER_MANAGEMENT
	//
	// output_power
	// https://code.hyprland.org/hyprwm/wlroots-hyprland/src/commit/46a686ce6b02724f42b8d9ab8b7aeed958d4c7f6/examples/output-power-management.c
	//

	struct Output
	{
		struct wl_output* wl_output;
		zwlr_output_power_v1* output_power;
		wl_list link;
	};

	static wl_list outputs;
	static zwlr_output_power_manager_v1* output_power_manager = NULL;

	void output_power_handle_mode(void* data, struct zwlr_output_power_v1* output_power, /*enum zwlr_output_power_v1_mode*/uint32_t mode)
	{
		struct Output* output = static_cast<Output*>(data);

		switch (mode)
		{
		case ZWLR_OUTPUT_POWER_V1_MODE_OFF:
			printf("Output %p disabled\n", output);
			break;
		case ZWLR_OUTPUT_POWER_V1_MODE_ON:
			printf("Output %p enabled\n", output);
			break;
		}

	}

	void output_power_handle_failed(void* data, struct zwlr_output_power_v1* output_power)
	{
		fprintf(stderr, "failed to set output power mode\n");
		//exit(EXIT_FAILURE);
	}

	static const struct zwlr_output_power_v1_listener output_power_listener = {
		.mode = output_power_handle_mode,
		.failed = output_power_handle_failed,
	};
	#endif

	#ifdef USE_KDE_IDLE
	org_kde_kwin_idle* idle = nullptr;
	wl_seat* seat = nullptr;

	#ifdef HORRIBLE
	#else
	org_kde_kwin_idle_timeout* timer = nullptr;
	#endif

	static void on_idle(void* data, struct org_kde_kwin_idle_timeout* org_kde_kwin_idle_timeout)
	{
		#ifdef HORRIBLE
		Horrible::OnIdle(org_kde_kwin_idle_timeout);
		#else
		printf("idle\n");
		#endif
	}

	static void on_resumed(void* data, struct org_kde_kwin_idle_timeout* org_kde_kwin_idle_timeout)
	{
		#ifdef HORRIBLE
		Horrible::OnUnblanked(org_kde_kwin_idle_timeout);
		#else
		printf("resumed\n");
		#endif
	}

	static org_kde_kwin_idle_timeout_listener idle_listener = 
	{
		.idle = on_idle,
		.resumed = on_resumed,
	};

	void SimulateUserActivity(bool instant)
	{
		if (!instant)
			org_kde_kwin_idle_timeout_simulate_user_activity(Horrible::gDefaultTimer);
		else
			org_kde_kwin_idle_timeout_simulate_user_activity(Horrible::gInstaTimer);
	}

	#endif

	// wl_registry

	void handleGlobal(void* data, wl_registry* registry, uint32_t name, const char* interface, uint32_t version)
	{
		//printf("handleGlobal() got interface %s\n", interface);

		#ifdef USE_IDLE_INHIBIT
		if (strcmp(interface, zwp_idle_inhibit_manager_v1_interface.name) == 0)
		{
			State* state = static_cast<State*>(data);
			state->idle_inhibit_manager = static_cast<zwp_idle_inhibit_manager_v1 *>(
				wl_registry_bind(registry, name, &zwp_idle_inhibit_manager_v1_interface, 1));
		}
		#endif
		#ifdef USE_OUTPUT_POWER_MANAGEMENT
		if (strcmp(interface, wl_output_interface.name) == 0)
		{
			Output* output = static_cast<Output*>(calloc(1, sizeof(Output)));
			output->wl_output = static_cast<wl_output*>(
				wl_registry_bind(registry, name, &wl_output_interface, 1));

			wl_list_insert(&outputs, &output->link);
		}
		else if (strcmp(interface, zwlr_output_power_manager_v1_interface.name) == 0)
		{
			output_power_manager = static_cast<zwlr_output_power_manager_v1*>(
				wl_registry_bind(registry, name, &zwlr_output_power_manager_v1_interface, 1));
		}
		#endif
		#ifdef USE_KDE_IDLE
		if (strcmp(interface, org_kde_kwin_idle_interface.name) == 0)
		{
			idle = static_cast<org_kde_kwin_idle*>(
				wl_registry_bind(registry, name, &org_kde_kwin_idle_interface, 1));
		}
		else if (strcmp(interface, "wl_seat") == 0)
		{
			seat = static_cast<wl_seat*>(
				wl_registry_bind(registry, name, &wl_seat_interface, 1));
		}        
		#endif
	}

	void handleGlobalRemove(void *data, wl_registry* registry, uint32_t name)
	{
		// Nothing here
	}

	const wl_registry_listener registry_listener =
	{
		.global = handleGlobal,
		.global_remove = handleGlobalRemove,
	};

	#ifdef USE_IDLE_INHIBIT
	// waybar::modules::IdleInhibitor::update()
	void SetInhibitorEnabled(bool enabled)
	{
		if (enabled)
		{
			assert(gState.idle_inhibit_manager);

			if (idle_inhibitor == nullptr)
			{
				idle_inhibitor = zwp_idle_inhibit_manager_v1_create_inhibitor(gState.idle_inhibit_manager, surface);
			}
		}
		else
		{
			if (idle_inhibitor)
			{
				zwp_idle_inhibitor_v1_destroy(idle_inhibitor);
				idle_inhibitor = nullptr;
			}
		}        
	}

	bool IsInhibitorEnabled()
	{
		return (idle_inhibitor != nullptr);
	}

	int Bang_DisableScreenSaver()
	{
		SetInhibitorEnabled(true);
		return 0;
	}

	int Bang_EnableScreenSaver()
	{
		SetInhibitorEnabled(false);
		return 0;
	}

	int Bang_IsScreenSaverEnabled()
	{
		bool screenSaverEnabled = !IsInhibitorEnabled();
		int ret = screenSaverEnabled ? 0 : 1;
		//printf("Bang_IsScreenSaverEnabled() returned %d (manager=%p, inhibitor=%p)\n", ret, gState.idle_inhibit_manager, idle_inhibitor);

		return ret;
	}
	#endif
}

// note: needs to be registered as ScreenSaverModule (not WayfireScreenSaverModule), as that's the API we'll query
REGISTER_MODULE_FACTORY(WayfireScreenSaver, ScreenSaverModule, WayfireScreenSaverModule);

WayfireScreenSaverModule::WayfireScreenSaverModule(const InitParams& initParams)
	: ScreenSaverModule(initParams)
{
	//GdkDisplay* gdk_display = gdk_display_get_default();
	//assert(GDK_IS_WAYLAND_DISPLAY(gdk_display));

	// TODO: further testing. for now we'll just set the global >_<
	Horrible::Timeout_Default = mScreenSaverSeconds;
}

void WayfireScreenSaverModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	ScreenSaverModule::InitMainWindow(initMainWindowState);

	using namespace Wayland; // TODO: move these properties

	// waybar::Client::main()
	GdkDisplay* gdk_display = gdk_display_get_default();

	printf("WayfireScreenSaverModule::InitMainWindow() ptr=%x WAYLAND_DISPLAY=%s\n",
		gdk_display,
		getenv("WAYLAND_DISPLAY"));

	assert(GDK_IS_WAYLAND_DISPLAY(gdk_display)); // WAYLAND_DISPLAY env missing?

	if (display = gdk_wayland_display_get_wl_display(gdk_display))
	{
		#ifdef USE_OUTPUT_POWER_MANAGEMENT
		// output-power-management
		wl_list_init(&outputs);
		#endif

		// waybar::Client::bindInterfaces()
		// registry_listener contains callbacks, so should call handleGlobal()
		registry = wl_display_get_registry(display);

		#ifdef USE_IDLE_INHIBIT
		void* data = gState;
		#else
		void* data = nullptr;
		#endif
		wl_registry_add_listener(registry, &registry_listener, data);
		wl_display_roundtrip(display);

		// waybar::Bar::onMap()
		GdkWindow* gdk_window = gtk_widget_get_window(GTK_WIDGET(initMainWindowState.mWindow));
		assert(gdk_window);

		surface = gdk_wayland_window_get_wl_surface(gdk_window);
		assert(surface);

		// idle
		#ifdef USE_IDLE_INHIBIT
		printf("idle_inhibit_manager=%p\n", gState.idle_inhibit_manager);

		Exec::RegisterBang("ss_is_enabled", Bang_IsScreenSaverEnabled);
		Exec::RegisterBang("ss_enable", Bang_EnableScreenSaver);
		Exec::RegisterBang("ss_disable", Bang_DisableScreenSaver);
		#endif

		// power
		#ifdef USE_OUTPUT_POWER_MANAGEMENT
		Output *output;
		wl_list_for_each(output, &outputs, link)
		{
			output->output_power = zwlr_output_power_manager_v1_get_output_power(output_power_manager, output->wl_output);
			zwlr_output_power_v1_add_listener(output->output_power, &output_power_listener, output);
		}
		wl_display_roundtrip(display);
		#endif

		// timeout
		#ifdef USE_KDE_IDLE
		printf("idle:%p seat=%p\n", idle, seat);
		if (idle && seat)
		{
			#ifdef HORRIBLE
			Horrible::gDefaultTimer = org_kde_kwin_idle_get_idle_timeout(idle, seat, Horrible::Timeout_Default * 1000);
			Horrible::gInstaTimer   = org_kde_kwin_idle_get_idle_timeout(idle, seat, Horrible::Timeout_Insta   * 1000);

			org_kde_kwin_idle_timeout_add_listener(Horrible::gDefaultTimer, &idle_listener, nullptr);
			org_kde_kwin_idle_timeout_add_listener(Horrible::gInstaTimer,   &idle_listener, nullptr);
			#else
			uint32_t timer_secs = Horrible::Timeout_Insta;
			timer = org_kde_kwin_idle_get_idle_timeout(idle, seat, timer_secs * 1000);
			if (timer)
				org_kde_kwin_idle_timeout_add_listener(timer, &idle_listener, &timer);
			#endif
		}
		#endif

		#if 0 // #labwc-touch: confirms waysland can see a touch interface
		// https://github.com/gooroom/gtk3/blob/b566a9d629f2f6ce1b2bf415c102a15a1d2d2495/gdk/wayland/gdkdevice-wayland.c#L3281
		if (wl_touch* touch = wl_seat_get_touch(seat))
			printf("seat: touch interface exists\n");

		if (wl_pointer* mouse = wl_seat_get_pointer(seat))
			printf("seat: pounter interface exists\n");
		#endif
	}

	#ifdef HORRIBLE
	OnScreenSaverBlankedState handler = GetOnScreenSaverBlankedState();
	Horrible::Init(handler);
	#endif
}

WayfireScreenSaverModule::~WayfireScreenSaverModule()
{
	#ifdef USE_IDLE_INHIBIT
	// kill inhibitor if we created one
	SetInhibitorEnabled(false);
	#endif
}

bool WayfireScreenSaverModule::IsBlanked()
{
	#ifdef HORRIBLE
	return Horrible::gBlanked;
	#else
	return false;
	#endif
}

void WayfireScreenSaverModule::ForceBlank()
{
	#ifdef HORRIBLE
	Horrible::Bang_BlankNow("", nullptr);
	#endif
}
