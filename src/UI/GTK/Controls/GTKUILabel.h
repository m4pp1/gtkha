#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUILabel : public GtkUIControl
{
public:
	GtkUILabel(const GtkUIFactoryState& globals, const UILabel& uiState, UILabel::EEllipsize ellipsize, EAlignment justify = EAlignment::Left)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* widget = gtk_label_new("");

		if (justify == EAlignment::Center)
			gtk_label_set_justify(GTK_LABEL(widget), GTK_JUSTIFY_CENTER);
		else if (justify == EAlignment::Right)
			gtk_label_set_justify(GTK_LABEL(widget), GTK_JUSTIFY_RIGHT);

		// gtk also supports PANGO_ELLIPSIZE_MIDDLE
		switch(ellipsize)
		{
		case UILabel::EEllipsize::Start:
			gtk_label_set_ellipsize(GTK_LABEL(widget), PANGO_ELLIPSIZE_START);
			gtk_widget_set_hexpand(widget, false);
			break;
		case UILabel::EEllipsize::End:
			gtk_label_set_ellipsize(GTK_LABEL(widget), PANGO_ELLIPSIZE_END);
			gtk_widget_set_hexpand(widget, false);
			break;
		case UILabel::EEllipsize::None:
			break;
		}

		mWidget = widget;
	}

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UILabel& label = UICast::ToLabel(control);

		GtkUIControl::CopyNativeToUIControl(label);
	}
	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UILabel& label = UICast::ToLabel(control);
		const char* text = label.mLabel.mText;

		GtkUIControl::CopyUIControlToNative(label);

		bool usePango = false;
		if (strchr(text, '<')) 
			usePango = true; // TODO: probably we should use a property. needs a change to Labels to read it

		if (usePango) 
			gtk_label_set_markup(GTK_LABEL(mWidget), text); // https://docs.gtk.org/Pango/pango_markup.html
		else
			gtk_label_set_label(GTK_LABEL(mWidget), text);
	}
};
