#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUISelect : public GtkUIControl
{
public:
	GtkUISelect(const GtkUIFactoryState& globals, const UISelect& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* select = gtk_combo_box_text_new();

		mWidget = select;
	}

	virtual void AttachSignals(void* callbackData) override
	{
		g_signal_connect(mWidget, "changed", G_CALLBACK(Static_DeviceChanged), callbackData);
	}

	virtual void Read(UIControl& control) const override
	{
		UISelect& select = UIState::ToSelect(control);

		GtkUIControl::Read(control);

        select.mSelected = gtk_combo_box_get_active(GTK_COMBO_BOX(mWidget));
	}
	virtual void Write(const UIControl& control) override
	{
		const UISelect& select = UIState::ToSelect(control);

		GtkUIControl::Write(control);

        gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(mWidget));
        for(const UISelect::Pair& pair : select.mOptions)
        {
            gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(mWidget), pair.mID.c_str(), pair.mText.c_str());
        }

        gtk_combo_box_set_active(GTK_COMBO_BOX(mWidget), select.mSelected);
	}

private:
	static void Static_DeviceChanged(GtkWidget *widget, gpointer data)
	{
		Static_SendMessage(widget, data);
	}
};
