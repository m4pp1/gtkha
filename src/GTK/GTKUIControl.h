#pragma once
#include "common.h"
#include "Device/Device.h"
#include "Device/DeviceMessage.h"
#include "Device/UIControl.h"
#include <gtk/gtk.h>

struct GtkGlobals
{
	GtkWidget* mGrid;
	GtkCssProvider* mProvider;
};

class GtkUIControl
{
public:
    // TODO: move me
    const int ButtonWidth = 100;
    const int ButtonHeight = 80;

    const int SliderWidth = 200;
    const int SliderHeight = -1;

    //
    typedef void (*TCallback)(GtkWidget* widget, int propertyID, DeviceMessage::Event event);
    static TCallback gCallback;

	GtkUIControl(const GtkGlobals& globals, const UIControl& uiState)
	{
	}

	virtual void Read(UIControl& control) const // copy (our const) gtk state to the (non-const) UIControl
	{
		control.mVisible = gtk_widget_get_visible(mWidget);
		control.mEnabled = gtk_widget_get_sensitive(mWidget);
	}
	virtual void Write(const UIControl& control) // copy (const) UIControl to our (non-const) vars
	{
		gtk_widget_set_visible(mWidget, control.mVisible);
		gtk_widget_set_sensitive(mWidget, control.mEnabled);
	}

	GtkWidget* GetWidget() { return mWidget; }

protected:
	static void Static_SendMessage(GtkWidget* widget, int data, DeviceMessage::Event event)
	{
        assert(gCallback);
        gCallback(widget, data, event);
	}

	GtkWidget* mWidget;
};
