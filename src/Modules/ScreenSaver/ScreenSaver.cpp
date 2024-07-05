#include "Modules/ScreenSaver/ScreenSaver.h"
/* TODO: remove this cpp? or can any common code go here
#include "Modules/ScreenSaver/X11/ScreenSaverX11.h"
#include "Modules/ScreenSaver/Wayland/ScreenSaverWayland.h"
#include <gdk/gdk.h>
#include <gdk/gdkwayland.h>
#include <gdk/gdkx.h>

enum class API
{
	X11,
	Wayland,

	Num
};

API gAPI = API::Num;

void ScreenSaver::Static_Init(GtkWindow* window)
{
    GdkDisplay* gdk_display = gdk_display_get_default();

    if (GDK_IS_WAYLAND_DISPLAY(gdk_display))
	{
		gAPI = API::Wayland;
		Wayland::Init(window);
	}
	else if (GDK_IS_X11_DISPLAY(gdk_display))
	{
		gAPI = API::X11;
		X11::Static_Init();
	}
}

void ScreenSaver::Static_Done()
{
	switch(gAPI)
	{
	case API::X11:
		X11::Static_Done();
		break;
	case API::Wayland:
		Wayland::Done();
		break;
	}	
}


bool ScreenSaver::Static_IsActive(unsigned long& idle)
{
	bool active = false;

	switch(gAPI)
	{
	case API::X11:
		active = X11::Static_IsActive(idle);
		break;
	case API::Wayland:
		active = Wayland::IsScreenSaverActive();
		break;
	}

	return active;
}

void ScreenSaver::Static_Activate()
{
	switch(gAPI)
	{
	case API::X11:
		X11::Static_Activate();
		break;
	case API::Wayland:
		Wayland::ActivateScreenSaver();
		break;
	}
}
*/