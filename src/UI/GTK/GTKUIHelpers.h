#pragma once
#include <gtk/gtk.h>

namespace GTKUIHelpers
{
	inline void SetLabel(GtkWidget* label, const char* text)
	{
		bool usePango = false;
		if (strchr(text, '<')) 
			usePango = true; // TODO: probably we should use a property. needs a change to Labels to read it

		if (usePango) 
			gtk_label_set_markup(GTK_LABEL(label), text); // https://docs.gtk.org/Pango/pango_markup.html
		else
			gtk_label_set_label(GTK_LABEL(label), text);
	}
}
