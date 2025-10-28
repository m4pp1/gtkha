#pragma once
#include "UI/GTK/GTKUIControl.h"

// don't new this, use one of the concrete types below instead
class GtkUIButtonAbstractBase : public GtkUIControl
{
	static constexpr bool DebugPressRelease = 0;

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

		if (DebugPressRelease)
		{
			// notes
			// - i'm hooking in the baseclass, as i have more toggles than buttons.
			//   probably this would be more useful to implement in the GtkUIButton.
			// - docs say we should enable flags on the window for these to work (at time or writing, i don't)
			// - message links below
			// - we get all the kinds of things you'd expect from a ui layer
			//   - 'press' is sent immediately
			//   - 'release' is sent regardless of whether your mouse (or touch) was over the button
			//   - 'clicked' isn't sent until we get the release, and only if you 'release' over the button
			// - this is sensible from a ui pov, but might prove frustrating for hooking.
			//   this is where an abstraction beyond state-tracking (ie. events) is more useful.
			//   we can see in the code below we can tell if the release was valid.
			// - possibly it would be cleaner to fake it and send pressed then released in GtkUIButton
			//   with two sets calls in GtkUIButton, in the same way we have one in GtkUIToggleButton.
			//   however, something has to be monitoring the state, 
			//   and all we currently have is bindings which update data, not bindings which cause payload

			// https://docs.gtk.org/gtk3/signal.Widget.button-press-event.html
			g_signal_connect(mWidget, "button-press-event",   G_CALLBACK(Static_ButtonPressed), callbackData);
			// https://docs.gtk.org/gtk3/signal.Widget.button-release-event.html
			g_signal_connect(mWidget, "button-release-event", G_CALLBACK(Static_ButtonReleased), callbackData);
		}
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

	static gboolean Static_ButtonPressed(GtkWidget *widget, GdkEventButton event, gpointer data)
	{
		Static_Debug(true, widget, event, data);
		return FALSE;
	}

	static gboolean Static_ButtonReleased(GtkWidget *widget, GdkEventButton event, gpointer data)
	{
		Static_Debug(false, widget, event, data);
		return FALSE;
	}

	static void Static_Debug(bool isPressed, GtkWidget *widget, GdkEventButton event, gpointer data)
	{
		GtkAllocation* alloc = g_new(GtkAllocation, 1);
		gtk_widget_get_allocation(widget, alloc);
		int w = alloc->width;
		int h = alloc->height;
		g_free(alloc);
		
		// #labwc-touch: on pi under labwc i'd expected GDK_SOURCE_TOUCHSCREEN, but we get GDK_SOURCE_MOUSE
		GdkInputSource inputSource = gdk_device_get_source(event.device);

		#if 0
		printf("%s. type=%d x=%d (w=%d) y=%d (h=%d)\n", isPressed ? "pressed" : "released", event.type, (int)event.x, w, (int)event.y, h);
		#else
		int x = (int)event.x;
		int y = (int)event.y;
		int inside = (x >= 0 && x < w) && (y >= 0 && y < h);
		printf("%s. inside=%d\n", isPressed ? "pressed" : "released", inside);
		#endif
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
