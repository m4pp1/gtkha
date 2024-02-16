#pragma once
#include "GTK/GTKUIControl.h"
#include <gtk/gtk.h>

// don't new this, use one of the concrete types below instead
class GtkUIButtonAbstractBase : public GtkUIControl
{
public:
	GtkUIButtonAbstractBase(const GtkGlobals& globals, int propertyID, const UIButton& uiState, GtkWidget* button)
		: GtkUIControl(globals, uiState)
	{
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		
		GtkWidget* child = nullptr;
		switch(uiState.mChildType)
		{
		case UIButton::EChildType::Text:
			child = gtk_label_new(uiState.mLabel.c_str());
			break;
		case UIButton::EChildType::Icon:
			// https://specifications.freedesktop.org/icon-naming-spec/icon-naming-spec-latest.html
			// TODO: no way of specifying size in UIButton currently, eg. GTK_ICON_SIZE_DIALOG
			child = gtk_image_new_from_icon_name(uiState.mIcon.c_str(), GTK_ICON_SIZE_LARGE_TOOLBAR);
			break;
		}
		assert(child);
		gtk_container_add(GTK_CONTAINER(button), child);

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

		if (button.mChildType == UIButton::EChildType::Text)
			gtk_button_set_label(GTK_BUTTON(mWidget), button.mLabel.c_str());
		// possibly we could gtk_button_set_icon() here, if we early out if unchanged and ensure we free old image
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
	GtkUIButton(const GtkGlobals& globals, int propertyID, const UIButton& uiState)
		: GtkUIButtonAbstractBase(globals, propertyID, uiState, gtk_button_new())
	{
	}
};

class GtkUIToggleButton : public GtkUIButtonAbstractBase
{
public:	
	GtkUIToggleButton(const GtkGlobals& globals, int propertyID, const UIButton& uiState)
		: GtkUIButtonAbstractBase(globals, propertyID, uiState, gtk_toggle_button_new())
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
