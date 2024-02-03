#pragma once
#include "gtk/gtkuicontrol.h"

class GtkUIButton : public GtkUIControl
{
public:
	GtkUIButton(const GtkGlobals& globals, int row, int col, int propertyID, const UIButton& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* button = gtk_toggle_button_new_with_label(uiState.mLabel.c_str());
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		
		gtk_grid_attach(GTK_GRID(globals.mGrid), button, col * Device::MaxColumns + 0, row, 1, 1);
		g_signal_connect(button, "clicked", G_CALLBACK(Static_DeviceToggle), GINT_TO_POINTER(propertyID));
		
		mWidget = button;
	}

	virtual void Read(UIControl& control) const override
	{
		UIButton& button = ToButton(control);

		GtkUIControl::Read(button);

		button.mPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mWidget));
	}
	virtual void Write(const UIControl& control) override
	{
		const UIButton& button = ToButton(control);

		GtkUIControl::Write(button);

		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mWidget), button.mPressed);
		gtk_button_set_label(GTK_BUTTON(mWidget), button.mLabel.c_str());
	}

private:
	static void Static_DeviceToggle(GtkWidget *widget, gpointer data)
	{
		Static_SendMessage(widget, GPOINTER_TO_INT(data), DeviceMessage::Event::EnableClicked);
	}
};
