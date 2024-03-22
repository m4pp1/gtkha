#pragma once
#include "UI/GTK/GTKUIControl.h"
#include <gtk/gtk.h>

// don't new this, use one of the concrete types below instead
class GtkUIButtonAbstractBase : public GtkUIControl
{
public:
	GtkUIButtonAbstractBase(const GtkGlobals& globals, int propertyID, const UIButton& uiState, GtkWidget* button)
		: GtkUIControl(globals, uiState)
	{
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		
		mChild = nullptr;
		switch(uiState.mChildType)
		{
		case UIButton::EChildType::Text:
			mChild = gtk_label_new(uiState.mLabel.c_str());
			gtk_label_set_justify(GTK_LABEL(mChild), GTK_JUSTIFY_CENTER); // useful for multi-line text
			break;
		case UIButton::EChildType::Icon:
			// TODO: no way of specifying size in UIButton currently, eg. GTK_ICON_SIZE_LARGE_TOOLBAR
			mChild = gtk_image_new_from_icon_name(uiState.mIcon.c_str(), GTK_ICON_SIZE_DIALOG);
			break;
		}
		assert(mChild);
		gtk_container_add(GTK_CONTAINER(button), mChild);

		g_signal_connect(button, "clicked", G_CALLBACK(Static_DeviceToggle), GINT_TO_POINTER(propertyID));
		
		mWidget = button;
	}

	virtual void Read(UIControl& control) const override
	{
		UIButton& button = UIState::ToButton(control);

		GtkUIControl::Read(button);
	}
	virtual void Write(const UIControl& control) override
	{
		const UIButton& button = UIState::ToButton(control);

		GtkUIControl::Write(button);

		if (button.mChildType == UIButton::EChildType::Text)
		{
			const char* text = button.mLabel.c_str();
			gtk_label_set_text(GTK_LABEL(mChild), text); // set_text() doesn't allow markup, but set_label() does?
		}
		// possibly we could gtk_button_set_icon() here, if we early out if unchanged and ensure we free old image
	}

private:
	static void Static_DeviceToggle(GtkWidget *widget, gpointer data)
	{
		Static_SendMessage(widget, GPOINTER_TO_INT(data));
	}

	GtkWidget* mChild;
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
		UIToggleButton& button = UIState::ToToggleButton(control);

		button.mPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mWidget));

		GtkUIButtonAbstractBase::Read(control);
	}

	virtual void Write(const UIControl& control) override
	{
		const UIToggleButton& button = UIState::ToToggleButton(control);

		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mWidget), button.mPressed);

		GtkUIButtonAbstractBase::Write(control);
	}
};
