//
// largely redundant grump preserved for posterity:
// this is sufficient for my needs on pi, but tbh this is pretty disgraceful state of affairs
// - i couldn't find any command line which reliably reports screen saver state on pi
//   - "xset q" generally says "Monitor is Off"
//   - elsewhere i use this to trigger the screensaver "xset dpms force off", which works, but doesn't change above return
//   - we can use "xrandr --output=DSI-1 --off", but this is pretty extreme and can only be undone with "xrandr --output=DSI-1 --auto"
//     it does correct the "xset q" result to say "On" when we turn it back on
//     it goes off again when we blank with "xset dpms force off"
//     but unblanking by pressing a key leaves it as "Monitor is Off"
// so i'm using XScreenSaverQueryInfo() to check this (with all the dependencies that requires)
// for forcing screen saver, we could use an external command, but i figured if we have one in c, let's have both
//
// results on various platforms
// - pi:   XScreenSaverQueryExtension() and XScreenSaverQueryInfo() reliably report state
//         XForceScreenSaver() fails, dpms should work
// - gwsl: XScreenSaverQueryExtension() reports the screensaver extension is present
//         but XScreenSaverQueryInfo() always return .state == ScreenSaverInternal (1)
//         likely this is because the idle time is high (possibly isn't being reset).
//         so IsBlanked() will always return true.
//         XForceScreenSaver() fails, idk why 
//         DPMSForceLevel() fails, because no dpms, tbh 'xset q' confirms this
// - debian distro running under virtualbox:
//         XScreenSaverQueryExtension() fails, XScreenSaverQueryInfo() even logs "lib:  extension "MIT-SCREEN-SAVER" missing on display ":0"."
//         XForceScreenSaver() returns 1
//         "DPMSForceLevel(display, DPMSModeOff);" fails with "Xlib:  extension "DPMS" missing on display ":0"" and returns 0
// - my chromebook doesn't report dpms either, so i'm assuming that would be as virtualbox

// less grumpy update
// - dpms funtions work well on pi and can also get screen state (eg. enabled/off - though maybe not the magic numbers) in addition to dpms state
// - obviously dpms isn't necessarily supported by all devices
//   for pi, remember to set DISPLAY=:0 or similar to ensure you're working on the remote device
//   x11 dpms isn't implemeted under wayland, see (clunky) wayland implementation elsewhere
// - definitely take care to always call XCloseDisplay(), as this flushes the command queue, otherwise nothing happens

#include "Modules/ScreenSaver/X11/X11ScreenSaverModule.h"
#include <gdk/gdk.h>
#include <gdk/gdkx.h>
#include <X11/Xlib.h>
#include <X11/extensions/scrnsaver.h>
#include <X11/extensions/dpms.h>
#include "Util/Exec.h"

//#define DEBUG_SCREEN_SAVER

static const char* DisplayName = nullptr;

// xset s off -dpms
static int Bang_DisableScreenSaver(const char* args, Exec::TStringArray* outStrings)
{
	Status status;
	if (Display* display = XOpenDisplay(DisplayName))
	{
		status = DPMSDisable(display); // clearly this enables DPMS not the screensaver
		XCloseDisplay(display);
	}

	return 0;
}

// xset s on +dpms
static int Bang_EnableScreenSaver(const char* args, Exec::TStringArray* outStrings)
{
	Status status;
	if (Display* display = XOpenDisplay(DisplayName))
	{
		status = DPMSEnable(display);
		XCloseDisplay(display);
	}

	return 0;
}

// xset q | grep -c "DPMS is Enabled"
static int Bang_IsScreenSaverEnabled(const char* args, Exec::TStringArray* outStrings)
{
	Status status;
	bool screenSaverEnabled = true;
	if (Display* display = XOpenDisplay(DisplayName))
	{
		#if 0
		int numExtensions;
		char** extensions = XListExtensions(display, &numExtensions);
		#endif

		int major, firstEvent, firstError;
		if (XQueryExtension(display, "DPMS", &major, &firstEvent, &firstError) == false)
		{
			// TODO: if we don't support DPMS we should really just be managing the screen saver state
			// for now, let's just add an early out to avoid DPMSInfo() spamming stderr
			screenSaverEnabled = false;
		}
		else
		{
			CARD16 powerLevel;
			BOOL state;
			status = DPMSInfo(display, &powerLevel, &state);

			if (status)
			{
				screenSaverEnabled = (state == 1);
			}
		}

		XCloseDisplay(display);
	}

	int ret = screenSaverEnabled ? 0 : 1;
	return ret;
}

// xset dpms force off
static int Bang_BlankNow(const char* args, Exec::TStringArray* outStrings)
{
	Status status;
	if (Display* display = XOpenDisplay(DisplayName))
	{
		status = DPMSForceLevel(display, DPMSModeOff);

		XCloseDisplay(display);
	};
	return 0;
}

// note: needs to be registered as ScreenSaverModule (not X11ScreenSaverModule), as that's the API we'll query
REGISTER_MODULE_FACTORY(X11ScreenSaver, ScreenSaverModule, X11ScreenSaverModule);

X11ScreenSaverModule::X11ScreenSaverModule(const InitParams& initParams)
	: ScreenSaverModule(initParams)
{
	// TODO: set timeout from mScreenSaverSeconds
	// possibly DPMSGetTimeouts() to get defaults, then DPMSSetTimeouts()?
}

void X11ScreenSaverModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	ScreenSaverModule::InitMainWindow(initMainWindowState);

	GdkDisplay* gdk_display = gdk_display_get_default();

	printf("X11ScreenSaverModule::InitMainWindow() ptr=%x DISPLAY=%s\n",
		gdk_display,
		getenv("DISPLAY"));

	assert(GDK_IS_X11_DISPLAY(gdk_display)); // Some X API still works under Wayland, but nothing DPMS related (on Pi, at least)

	Exec::RegisterBang("ss_is_enabled", Bang_IsScreenSaverEnabled);
	Exec::RegisterBang("ss_enable", Bang_EnableScreenSaver);
	Exec::RegisterBang("ss_disable", Bang_DisableScreenSaver);        
	Exec::RegisterBang("ss_blanknow", Bang_BlankNow);        
}

bool X11ScreenSaverModule::IsBlanked()
{
	bool blanked = false;

	// howto: https://stackoverflow.com/questions/11887679/how-does-x11-xscreensaver-know-how-long-ive-been-idle-xprintidle-unhelpful
	// docs: https://linux.die.net/man/3/xscreensaverqueryinfo
	// info.state is a value from saver.h (ScreenSaverOff, ScreenSaverOn, ScreenSaverCycle, ScreenSaverDisabled)
	// info.kind                          (ScreenSaverBlanked, ScreenSaverInternal, ScreenSaverExternal)

	if (Display* display = XOpenDisplay(DisplayName))
	{
		int event_base, error_base;
		int ret = XScreenSaverQueryExtension(display, &event_base, &error_base);

		#ifdef DEBUG_SCREEN_SAVER
		if (ret)
			printf("XScreenSaverQueryExtension() success event:%d error:%d\n", event_base, error_base);
		else
			printf("XScreenSaverQueryExtension() fail\n");
		#endif

		if (ret)
		{
			// read state
			bool gotState = false;
			if (XScreenSaverInfo* info = XScreenSaverAllocInfo())
			{
				if (XScreenSaverQueryInfo(display, DefaultRootWindow(display), info))
				{
					#ifdef DEBUG_SCREEN_SAVER
					printf("state: %lu\n", info->state);
					printf("kind: %lu\n", info->kind);
					printf("idle time: %lu\n", info->idle); // idle time
					printf("til_or_since: %lu\n", info->til_or_since);
					#endif

					#if 0
					blanked = (info->state != ScreenSaverBlanked); // Blanked is a value for 'kind'
					#else
					blanked = (info->state == ScreenSaverOn);
					#endif
					//idle = info->idle;

					gotState = true;
				}
				XFree(info);
			}

			#ifdef DEBUG_SCREEN_SAVER
			if (!gotState) // either allor or query failed
				printf("failed to get screen saver state\n");
			#endif
		}

		XCloseDisplay(display);
	}

	return blanked;
}

void X11ScreenSaverModule::ForceBlank()
{
	Bang_BlankNow("", nullptr);
}
