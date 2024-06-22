//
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
//         so IsActive() will always return true.
//         XForceScreenSaver() fails, idk why 
//         DPMSForceLevel() fails, because no dpms, tbh 'xset q' confirms this
// - debian distro running under virtualbox:
//         XScreenSaverQueryExtension() fails, XScreenSaverQueryInfo() even logs "lib:  extension "MIT-SCREEN-SAVER" missing on display ":0"."
//         XForceScreenSaver() returns 1
//         "DPMSForceLevel(display, DPMSModeOff);" fails with "Xlib:  extension "DPMS" missing on display ":0"" and returns 0
// - my chromebook doesn't report dpms either, so i'm assuming that would be as virtualbox

#include "Util/ScreenSaver.h"
#include "Util/Wayland.h"
#include <X11/Xlib.h>
#include <X11/extensions/scrnsaver.h>
#include <X11/extensions/dpms.h>

//#define DEBUG_SCREEN_SAVER

bool ScreenSaver::Static_IsActive(unsigned long& idle)
{
	bool active = false;

	if (Wayland::GetAPI() == Wayland::API::X11)
	{
		// howto: https://stackoverflow.com/questions/11887679/how-does-x11-xscreensaver-know-how-long-ive-been-idle-xprintidle-unhelpful
		// docs: https://linux.die.net/man/3/xscreensaverqueryinfo
		// info.state is a value from saver.h (ScreenSaverOff, ScreenSaverOn, ScreenSaverCycle, ScreenSaverDisabled)
		// info.kind                          (ScreenSaverBlanked, ScreenSaverInternal, ScreenSaverExternal)

		if (Display* display = XOpenDisplay(0))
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

						active = (info->state != ScreenSaverBlanked);
						idle = info->idle;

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
	}
	else if (Wayland::GetAPI() == Wayland::API::Wayland)
	{
		active = Wayland::IsScreenSaverActive();
	}

	return active;
}

void ScreenSaver::Static_Activate()
{
	if (Wayland::GetAPI() == Wayland::API::X11)
	{
		#if 1
		if (Display* display = XOpenDisplay(0))
		{
			// https://stackoverflow.com/questions/60477195/turning-off-monitor-in-c
			int ret = DPMSForceLevel(display, DPMSModeOff);

			#ifdef DEBUG_SCREEN_SAVER
			printf("DPMSForceLevel() returned %d\n", ret); // >0 is good
			#endif

			XCloseDisplay(display); // essential: seems to 'flush'
		}
		else printf("XOpenDisplay() failed\n");
		#else
		system("xset dpms force off");
		#endif
	}
	else if (Wayland::GetAPI() == Wayland::API::Wayland)
	{
		Wayland::ActivateScreenSaver();
	}
}
