#pragma once
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIHelpers.h"

// gtk also supports text, might be nicer to put the progress there
class GtkUIProgressBar : public GtkUIControl
{
public:
	GtkUIProgressBar(const GtkUIFactoryState& globals, const UIProgressBar& uiState)
		: GtkUIControl(globals, uiState)
	{
		// overlay suggestion from: https://stackoverflow.com/a/63044143
		GtkWidget* widget_overlay = gtk_overlay_new();

		mProgressBar = gtk_progress_bar_new();
		gtk_overlay_add_overlay(GTK_OVERLAY(widget_overlay), mProgressBar);

		mLabel = gtk_label_new(NULL);
		gtk_overlay_add_overlay(GTK_OVERLAY(widget_overlay), mLabel);

		// note: mWidget will be the Overlay, not the ProgressBar (ie. respect the hierarchy)
		mWidget = widget_overlay;
	}
	~GtkUIProgressBar()
	{
		if (mProvider)
			g_object_unref(mProvider);

		g_object_unref(mProgressBar);
		g_object_unref(mLabel);
	}

	// note: the uiState passed into the ctor is just what GtkUIFactory::CreateProgressBar() created,
	// so we can't read mSizeY there. reasonable workaround is to do it here instead
	virtual void ApplyLayout(const UIControl& uiControl) override
	{
		GtkUIControl::ApplyLayout(uiControl);

		// gtk defaults to having a short progress bar, which doesn't fill the region
		// and afaics the only way of setting the height is setting an explicit value.
		//
		// so we'll rely on the user to do this, possibly having a default, like ButtonHeight might be preferable.
		// see also GtkUIListbox, which explicitly defaults to 80 in its code (instead of using mSizeY).
		// also a protected helper function to create a provider might be nice
		char css[256];
		sprintf(css, "progress, trough { min-height: %dpx; }", uiControl.mSizeY.Get());
		mProvider = GTKUIHelpers::CreateAndApplyProvider(mProgressBar, css);
	}

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UIProgressBar& progressBar = UICast::ToProgressBar(control);

		GtkUIControl::CopyNativeToUIControl(progressBar);

		progressBar.mValue.Set((float)gtk_progress_bar_get_fraction(GTK_PROGRESS_BAR(mProgressBar)));
	}
	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UIProgressBar& uiProgressBar = UICast::ToProgressBar(control);
		GtkUIControl::CopyUIControlToNative(uiProgressBar);

		gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(mProgressBar), uiProgressBar.mValue.Get());

		const char* text = uiProgressBar.mLabel.Get();

		// we can't do this from the constructor as we likely don't have the text yet.
		// specifying a font name/description in the UIControl that might be less weird.
		if (!mDoneVAlignFix)
		{
			static const char* FONT_SPAN = "font=\"";
			if (const char* font = strstr(text, FONT_SPAN))
			{
				font += strlen(FONT_SPAN);
				if (const char* unquote = strchr(font, '\"'))
				{
					std::string fontName(font, unquote - font);
					VCentreText(mLabel, fontName.c_str());
				}
				mDoneVAlignFix = true;
			}
		}
		GTKUIHelpers::SetLabel(mLabel, text);
	}

private:
	// - workaround for "Nimbus Sans Narrow 40", which has vertical offset issues
	//   note: specifying a 'rise' with the span to apply a vertical offset didn't help
	// - in theory we can use the less-destructive gtk_label_set_text()
	//   as gtk_label_set_pango will stomp other attributes.
	//   maybe setting the font via attributes can avoid all this.
	// - solution from google ai, with some minor tinkering after
	void VCentreText(GtkWidget* label, const char* fontDescription)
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

	GtkCssProvider* mProvider = nullptr;
	GtkWidget* mProgressBar;
	GtkWidget* mLabel;
	bool mDoneVAlignFix = false;
};
