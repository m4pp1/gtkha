#pragma once
#include "UI/GTK/GTKUIControl.h"

// don't new this, use one of the concrete types below instead
class GtkUIButtonAbstractBase : public GtkUIControl
{
public:
	GtkUIButtonAbstractBase(const GtkUIFactoryState& globals, UIButton& uiState, GtkWidget* button, UIButton::EChildType childType, const char* initial)
		: GtkUIControl(globals, uiState)
		, mChildType(childType)
	{
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		
		mChild = nullptr;
		switch(mChildType)
		{
		case UIButton::EChildType::Text:
			if (initial)
				uiState.mLabel = initial;
			mChild = gtk_label_new(uiState.mLabel.c_str());
			gtk_label_set_justify(GTK_LABEL(mChild), GTK_JUSTIFY_CENTER); // useful for multi-line text
			break;
		case UIButton::EChildType::Icon:
			if (initial) 
				uiState.mIcon = initial;
			// TODO: no way of specifying size in UIButton currently, eg. GTK_ICON_SIZE_LARGE_TOOLBAR
			mChild = gtk_image_new_from_icon_name(uiState.mIcon.c_str(), GTK_ICON_SIZE_DIALOG);
			break;
		}
		assert(mChild);
		gtk_container_add(GTK_CONTAINER(button), mChild);

		mWidget = button;
	}

	virtual void AttachSignals(void* callbackData) override
	{
		g_signal_connect(mWidget, "clicked", G_CALLBACK(Static_DeviceToggle), callbackData);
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

		if (mChildType == UIButton::EChildType::Text)
		{
			const char* text = button.mLabel.c_str();
			gtk_label_set_text(GTK_LABEL(mChild), text); // set_text() doesn't allow markup, but set_label() does?
		}
		// possibly we could gtk_button_set_icon() here, if we early out if unchanged and ensure we free old image
	}

private:
	static void Static_DeviceToggle(GtkWidget *widget, gpointer data)
	{
		Static_SendMessage(widget, data);
	}

	GtkWidget* mChild;
	UIButton::EChildType mChildType;
};

class GtkUIButton : public GtkUIButtonAbstractBase
{
public:
	GtkUIButton(const GtkUIFactoryState& globals, UIButton& uiState, UIButton::EChildType childType, const char* initial)
		: GtkUIButtonAbstractBase(globals, uiState, gtk_button_new(), childType, initial)
	{
	}
};

class GtkUIToggleButton : public GtkUIButtonAbstractBase
{
public:	
	GtkUIToggleButton(const GtkUIFactoryState& globals, UIButton& uiState, UIButton::EChildType childType, const char* initial)
		: GtkUIButtonAbstractBase(globals, uiState, gtk_toggle_button_new(), childType, initial)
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
