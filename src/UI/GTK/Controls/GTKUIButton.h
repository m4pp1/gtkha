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
		mChild = nullptr;
		switch(mChildType)
		{
		case UIButton::EChildType::Text:
			if (initial)
				uiState.mLabel.Set(initial);
			mChild = gtk_label_new(uiState.mLabel.mText);
			gtk_label_set_justify(GTK_LABEL(mChild), GTK_JUSTIFY_CENTER); // useful for multi-line text
			break;
		case UIButton::EChildType::Icon:
			if (initial) 
				uiState.mIcon.Set(initial);
			// TODO: no way of specifying size in UIButton currently, eg. GTK_ICON_SIZE_LARGE_TOOLBAR
			mChild = gtk_image_new_from_icon_name(uiState.mIcon.mText, GTK_ICON_SIZE_DIALOG);
			break;
		}
		assert(mChild);
		gtk_container_add(GTK_CONTAINER(button), mChild);

		mWidget = button;
	}

	virtual void ConnectSignals(void* callbackData) override
	{
		g_signal_connect(mWidget, "clicked", G_CALLBACK(Static_DeviceClicked), callbackData);
	}

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UIButton& button = UICast::ToButton(control);

		GtkUIControl::CopyNativeToUIControl(button);
	}
	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UIButton& button = UICast::ToButton(control);

		GtkUIControl::CopyUIControlToNative(button);

		if (mChildType == UIButton::EChildType::Text)
		{
			std::string text = button.mLabel.mText;
			text += button.mLabelSuffix.mText;

			gtk_label_set_text(GTK_LABEL(mChild), text.c_str()); // set_text() doesn't allow markup, but set_label() does?
		}
		// possibly we could gtk_button_set_icon() here, if we early out if unchanged and ensure we free old image
	}

private:
	static void Static_DeviceClicked(GtkWidget *widget, gpointer data)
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

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UIToggleButton& button = UICast::ToToggleButton(control);

		button.mPressed.Set(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mWidget)));

		GtkUIButtonAbstractBase::CopyNativeToUIControl(control);
	}

	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UIToggleButton& button = UICast::ToToggleButton(control);

		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mWidget), button.mPressed.mValue);

		GtkUIButtonAbstractBase::CopyUIControlToNative(control);
	}
};
