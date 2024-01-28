#include "screensaver.h"
#include <X11/Xlib.h>
#include <X11/extensions/scrnsaver.h>

bool ScreenSaver::Static_IsActive()
{
	// howto: https://stackoverflow.com/questions/11887679/how-does-x11-xscreensaver-know-how-long-ive-been-idle-xprintidle-unhelpful
	// docs: https://linux.die.net/man/3/xscreensaverqueryinfo
	// info.state is a value from saver.h (ScreenSaverOff, ScreenSaverOn, ScreenSaverCycle, ScreenSaverDisabled)
	// info.kind                          (ScreenSaverBlanked, ScreenSaverInternal, ScreenSaverExternal)

    if (Display* display = XOpenDisplay(0))
    {
		// read state
		bool gotState = false;
        if (XScreenSaverInfo* info = XScreenSaverAllocInfo())
        {
            if (XScreenSaverQueryInfo(display, DefaultRootWindow(display), info))
			{
				printf("state: %lu\n", info->state);
				printf("kind: %lu\n", info->kind);
				printf("idle time: %lu\n", info->idle); // idle time
				gotState = true;
			}
			XFree(info);
        }
		if (!gotState)
			printf("failed to get screen saver state\n");

		// force:
		// above docs looked like XScreenSaverSetAttributes() and ForceScreenSaver
		// https://linux.die.net/man/3/xforcescreensaver
		int ret = XForceScreenSaver(display, ScreenSaverActive);
		printf("XForceScreenSaver() returned %d\n", ret);
    }
    return false;
}
