#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIFactory.h"
#include <gtk/gtk.h>

GtkUIControl::GtkUIControl(const GtkUIFactoryState& globals, const UIControl& uiState)
{
    mCallbackData.mFactoryState = globals;
    mCallbackData.mUIControl = (UIControl*)&uiState;
}

void GtkUIControl::Read(UIControl& control) const // copy (our const) gtk state to the (non-const) UIControl
{
    control.mVisible = gtk_widget_get_visible(mWidget);
    control.mEnabled = gtk_widget_get_sensitive(mWidget);
}

void GtkUIControl::Write(const UIControl& control) // copy (const) UIControl to our (non-const) vars
{
    gtk_widget_set_visible(mWidget, control.mVisible);
    gtk_widget_set_sensitive(mWidget, control.mEnabled);
}
