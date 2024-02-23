#pragma once
#include "GTK/GTKUIControl.h"

class GtkUILabel : public GtkUIControl
{
public:
	GtkUILabel(const GtkGlobals& globals, int propertyID, const UILabel& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* slider = gtk_label_new("");

		mWidget = slider;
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
