#pragma once
#include "UI/GTK/GTKUIControl.h"
#include <gtk/gtk.h>
#include "webkit2/webkit2.h"

class GtkUIWebView : public GtkUIControl
{
public:
	GtkUIWebView(const GtkUIFactoryState& globals, const UIWebView& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* webView = webkit_web_view_new();

		mWidget = webView;
	}

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UIWebView& webView = UICast::ToWebView(control);

		GtkUIControl::CopyNativeToUIControl(webView);
	}
	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UIWebView& webView = UICast::ToWebView(control);

		GtkUIControl::CopyUIControlToNative(webView);

		const char* newURL = webView.mURL.Get();
		if (strcmp(newURL, mLastURL.Get()))
		{
			webkit_web_view_load_uri(WEBKIT_WEB_VIEW(mWidget), newURL);
			mLastURL.Set(newURL);
		}
	}

private:
	mutable FixedStringPropertyData mLastURL;
};
