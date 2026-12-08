#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIFactory.h"
#include <gtk/gtk.h>

bool GtkUIControl::gCallbackEnabled = true;

GtkUIControl::GtkUIControl(const GtkUIFactoryState& globals, const UIControl& uiState)
{
	// mCallbackData was previously set here, now moved to GtkUIFactory::SetupControl()
}

void GtkUIControl::ApplyLayout(const UIControl& uiControl)
{
	static_assert(UIControl::Auto == -1); // sanity check Auto maps to gtk's auto-size
	if (uiControl.mSizeX.mValue != -1 || 
		uiControl.mSizeY.mValue != -1)
	{
		// calling the function at all seems to have some layout consequences (eg. for grids)
		gtk_widget_set_size_request(mWidget, uiControl.mSizeX.mValue, uiControl.mSizeY.mValue);
	}

	if (uiControl.mDebugName.size())
		gtk_widget_set_name(mWidget, uiControl.mDebugName.c_str());
}

void GtkUIControl::CopyNativeToUIControl(UIControl& control) const // copy (our const) gtk state to the (non-const) UIControl
{
	control.mVisible = gtk_widget_get_visible(mWidget);
	control.mEnabled.Set(gtk_widget_get_sensitive(mWidget));
}

void GtkUIControl::CopyUIControlToNative(const UIControl& control) // copy (const) UIControl to our (non-const) vars
{
	gtk_widget_set_visible(mWidget, control.mVisible);
	gtk_widget_set_sensitive(mWidget, control.mEnabled.Get());
}

// - for horrible reasons, the y is relative to what Windows refers to as the 'client area' of the window,
//   ie. the area inside the window decorations (eg. title bar).
//   ie. if you want screen space you have to add on the title bar height and the pi's taskbar height.
//   the best i have is to work this out by eye. detail of attempts:
//   - i didn't bother trying to work out the title bar height as the taskbar height was hellish enough.
//   - if you call gtk_widget_get_toplevel() you get the same as 'gApplicationState.mWindow'
//     and while we can iterate gdk_screen_get_toplevel_windows(), we get two, 
//     and their gdk_window_get_position() has a y of 0.
//     there is also the concept of the 'gdk_get_default_root_window' but this was also at y=0
//   - i'd have expected getting the gdk_monitor_get_workarea() would have meant we got the area less
//     the taskbar, as again there are comparable concepts on Windows, but it just returns the full screen.
//     idk if the error here is in my understanding, in the pi's taskbar implementation, or a problem with
//     wayland (which the ext-zones protocol looks like it's very gradually progressing towards being useful)
void GtkUIControl::DebugLogDimensions()
{
	GtkWidget* testWidget = mWidget;
	GtkWidget* rootWidget = gtk_widget_get_toplevel(testWidget); // matches 'gApplicationState.mWindow'

	gint width, height;
	GtkAllocation* alloc = g_new(GtkAllocation, 1);
	gtk_widget_get_allocation(testWidget, alloc);
	width = alloc->width;
	height = alloc->height;
	g_free(alloc);

	// - this method is only called when we receive a camera event
	//   i faked it by hacking the yaml so instead of calling !sparkfun_twistClick it calls !twistClicked
	// - get screenspace dimensions of page, per https://stackoverflow.com/a/2089257
	gint wx, wy;
	gtk_widget_translate_coordinates(testWidget, rootWidget, 0, 0, &wx, &wy);
	printf("TL: %d,%d\n", wx, wy);

	gtk_widget_translate_coordinates(testWidget, rootWidget, width, height, &wx, &wy);
	printf("BR: %d,%d\n", wx, wy);
}
