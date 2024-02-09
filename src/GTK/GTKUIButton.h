#pragma once
#include "GTK/GTKUIControl.h"

// don't new this, use one of the concrete types below instead
class GtkUIButtonAbstractBase : public GtkUIControl
{
public:
	GtkUIButtonAbstractBase(const GtkGlobals& globals, int row, int col, int propertyID, const UIButton& uiState, GtkWidget* button)
		: GtkUIControl(globals, uiState)
	{
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		
		gtk_grid_attach(GTK_GRID(globals.mGrid), button, col * Device::MaxColumns + 0, row, 1, 1);
		g_signal_connect(button, "clicked", G_CALLBACK(Static_DeviceToggle), GINT_TO_POINTER(propertyID));
		
		mWidget = button;
	}

	virtual void Read(UIControl& control) const override
	{
		UIButton& button = ToButton(control);

		GtkUIControl::Read(button);
	}
	virtual void Write(const UIControl& control) override
	{
		const UIButton& button = ToButton(control);

		GtkUIControl::Write(button);

		gtk_button_set_label(GTK_BUTTON(mWidget), button.mLabel.c_str());
	}

private:
	static void Static_DeviceToggle(GtkWidget *widget, gpointer data)
	{
		Static_SendMessage(widget, GPOINTER_TO_INT(data));
	}
};

class GtkUIButton : public GtkUIButtonAbstractBase
{
public:
	GtkUIButton(const GtkGlobals& globals, int row, int col, int propertyID, const UIButton& uiState)
		: GtkUIButtonAbstractBase(globals, row, col, propertyID, uiState, gtk_button_new_with_label(uiState.mLabel.c_str()))
	{
	}
};

class GtkUIToggleButton : public GtkUIButtonAbstractBase
{
public:	
	GtkUIToggleButton(const GtkGlobals& globals, int row, int col, int propertyID, const UIButton& uiState)
		: GtkUIButtonAbstractBase(globals, row, col, propertyID, uiState, gtk_toggle_button_new_with_label(uiState.mLabel.c_str()))
	{
	}

	virtual void Read(UIControl& control) const override
	{
		UIToggleButton& button = ToToggleButton(control);

		button.mPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mWidget));

		GtkUIButtonAbstractBase::Read(control);
	}

	virtual void Write(const UIControl& control) override
	{
		const UIToggleButton& button = ToToggleButton(control);

		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mWidget), button.mPressed);

		GtkUIButtonAbstractBase::Write(control);
	}
};
