#pragma once
#include "UI/GTK/GTKUIControl.h"
#include <gtk/gtk.h>

class GtkUILabel : public GtkUIControl
{
public:
	GtkUILabel(const GtkGlobals& globals, int propertyID, const UILabel& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* widget = gtk_label_new("");

		// gtk also supports PANGO_ELLIPSIZE_MIDDLE
		switch(uiState.mEllipsize)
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

	virtual void Read(UIControl& control) const override
	{
		UILabel& label = UIState::ToLabel(control);

		GtkUIControl::Read(label);
	}
	virtual void Write(const UIControl& control) override
	{
		const UILabel& label = UIState::ToLabel(control);
		const char* text = label.mLabel.c_str();

		GtkUIControl::Write(label);

		bool usePango = false;
		if (strchr(text, '<')) 
			usePango = true; // TODO: probably we should use a property. needs a change to Labels to read it

		if (usePango) 
			gtk_label_set_markup(GTK_LABEL(mWidget), text); // https://docs.gtk.org/Pango/pango_markup.html
		else
			gtk_label_set_label(GTK_LABEL(mWidget), text);
	}
};
