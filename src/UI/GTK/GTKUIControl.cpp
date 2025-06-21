#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIFactory.h"
#include <gtk/gtk.h>

GtkUIControl::GtkUIControl(const GtkUIFactoryState& globals, const UIControl& uiState)
{
	// check for: no call to UIFactory::SetState() was made by this point so our caller passed in null
	const GtkUIFactoryState* pGlobals = &globals;
	assert(pGlobals);

	mCallbackData.mFactoryState = globals;
	mCallbackData.mUIControl = (UIControl*)&uiState;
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
	control.mEnabled = gtk_widget_get_sensitive(mWidget);
}

void GtkUIControl::CopyUIControlToNative(const UIControl& control) // copy (const) UIControl to our (non-const) vars
{
	gtk_widget_set_visible(mWidget, control.mVisible);
	gtk_widget_set_sensitive(mWidget, control.mEnabled);
}
