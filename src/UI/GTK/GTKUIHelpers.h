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

	// - workaround for "Nimbus Sans Narrow 40", which has vertical offset issues
	//   note: specifying a 'rise' with the span to apply a vertical offset didn't help
	// - in theory we can use the less-destructive gtk_label_set_text()
	//   as gtk_label_set_pango will stomp other attributes.
	//   maybe setting the font via attributes can avoid all this.
	// - solution from google ai, with some minor tinkering after
	void VCentreLabel(GtkWidget* label, const char* fontDescription)
	{
		// fixed string to do our height calculation from (rather than doing it per frame and getting jitter as text changes)
		const char* fixedString = "0";

		PangoAttrList* attrs = pango_attr_list_new();
		{
			PangoFontDescription* desc = pango_font_description_from_string(fontDescription);
			pango_attr_list_insert(attrs, pango_attr_font_desc_new(desc));
			pango_attr_list_insert(attrs, pango_attr_font_features_new("tnum=1")); // "use tabular figures" to reduce "horizontal wiggle"
			pango_font_description_free(desc);
			gtk_label_set_attributes(GTK_LABEL(label), attrs);
			pango_attr_list_unref(attrs);
		}

		PangoRectangle ink, logical;
		{
			PangoLayout* probe = gtk_widget_create_pango_layout(label, fixedString);
			pango_layout_set_attributes(probe, gtk_label_get_attributes(GTK_LABEL(label)));

			pango_layout_get_pixel_extents(probe, &ink, &logical);
			g_object_unref(probe);
		}

		// positive when ink sits above logical center (e.g. caps/digits).
		int offset_px = (logical.y + logical.height / 2) - (ink.y + ink.height / 2);

		// 2 * offset_px on one side shifts a GTK_ALIGN_CENTER widget by offset_px.
		char* css = offset_px >= 0
			? g_strdup_printf("label { margin-top: %dpx; margin-bottom: 0px; }",  2 * offset_px)
			: g_strdup_printf("label { margin-top: 0px; margin-bottom: %dpx; }", -2 * offset_px);

		const char* providerCacheName = "ink-center-css";
		GtkCssProvider* provider = GTK_CSS_PROVIDER(g_object_get_data(G_OBJECT(label), providerCacheName));
		if (!provider)
		{
			provider = gtk_css_provider_new();
			gtk_style_context_add_provider(
				gtk_widget_get_style_context(label),
				GTK_STYLE_PROVIDER(provider),
				GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
			// note: the g_object_unref on the end removes our reference: it isn't leaked
			g_object_set_data_full(G_OBJECT(label), providerCacheName, provider, g_object_unref);
		}

		gtk_css_provider_load_from_data(provider, css, -1, NULL);
		g_free(css);
	}
}
