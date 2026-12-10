#pragma once
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIHelpers.h"

// gtk also supports text, might be nicer to put the progress there
class GtkUIProgressBar : public GtkUIControl
{
public:
	GtkUIProgressBar(const GtkUIFactoryState& globals, const UIProgressBar& uiState, const char* pangoFontDescription)
		: GtkUIControl(globals, uiState)
	{
		// overlay suggestion from: https://stackoverflow.com/a/63044143
		GtkWidget* widget_overlay = gtk_overlay_new();

		mProgressBar = gtk_progress_bar_new();
		gtk_overlay_add_overlay(GTK_OVERLAY(widget_overlay), mProgressBar);

		mLabel = gtk_label_new(NULL);
		gtk_overlay_add_overlay(GTK_OVERLAY(widget_overlay), mLabel);

		if (pangoFontDescription)
			GTKUIHelpers::VCentreLabel(mLabel, pangoFontDescription);

		// note: mWidget will be the Overlay, not the ProgressBar (ie. respect the hierarchy)
		mWidget = widget_overlay;
	}
	~GtkUIProgressBar()
	{
		if (mProvider)
			g_object_unref(mProvider);

		#if 0 // afaics since the baseclass has destroyed mWidget, these attached widgets have also gone
		g_object_unref(mProgressBar);
		g_object_unref(mLabel);
		#endif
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
		GTKUIHelpers::SetLabel(mLabel, text);
	}

private:
	GtkCssProvider* mProvider = nullptr;
	GtkWidget* mProgressBar;
	GtkWidget* mLabel;
	bool mDoneVAlignFix = false;
};
