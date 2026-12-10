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

	inline GtkCssProvider* CreateAndApplyProvider(GtkWidget* widget, const char* css)
	{
		GtkCssProvider* provider = gtk_css_provider_new();

		if (gboolean ok = gtk_css_provider_load_from_data(provider, css, strlen(css), nullptr))
			if (GtkStyleContext* context = gtk_widget_get_style_context(widget))
				gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

		return provider;
	}
}
