#pragma once
#include "GTK/GTKUIControl.h"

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
		UILabel& label = ToLabel(control);

		GtkUIControl::Read(label);
	}
	virtual void Write(const UIControl& control) override
	{
		const UILabel& label = ToLabel(control);

		GtkUIControl::Write(label);

		gtk_label_set_label(GTK_LABEL(mWidget), label.mLabel.c_str());
	}
};
