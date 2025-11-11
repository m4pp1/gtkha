// notes
// - webkit_web_view_set_is_muted(webView, TRUE/FALSE): 
//   we could tie this to a property
// - mynoise.net uses [window.Audio]context.suspend() and context.resume
//   suspend is intended to reduce cpu usage, 
//   but it takes a significant amount of time to resume (>10sec) here.
//   possibly we can patch the loaded html by dom iteration, this looked involved.
// - AudioContext also hijacks the media buttons once it is instantiated
//   and doesn't release them. forcing webkit to terminate can fix this.
//   this is part of the "navigator.mediaSession" interface,
//   which is used for pause (see above) and hooking events
//   ('play', 'pause', 'nexttrack') and providing media information.
//   ENABLE_MEDIA_SESSION can define this in webkit, though there
//   is no committed api to control it dynamically:
//   webkit_settings_get_enable_media_session pr wasn't merged
// - WebKitInputMethodContext is intended for Input Method Editor
//   and only applies to text entry fields afaics

#pragma once
#include "UI/GTK/GTKUIControl.h"
#include <gtk/gtk.h>
#include "webkit2/webkit2.h"

class GtkUIWebView : public GtkUIControl
{
	static constexpr bool LogEvents = 0;

public:
	GtkUIWebView(const GtkUIFactoryState& globals, const UIWebView& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* webView = webkit_web_view_new();

		mWidget = webView;
	}

	virtual void ConnectSignals(void* callbackData) override
	{
		g_signal_connect(mWidget, "load-changed", G_CALLBACK(Static_WebViewLoadChanged), callbackData);
		g_signal_connect(mWidget, "load-failed", G_CALLBACK(Static_LoadFailed), callbackData);
		//g_signal_connect(mWidget, "key-press-event", G_CALLBACK(Static_KeyPressed), NULL);
		g_signal_connect(mWidget, "web-process-crashed", G_CALLBACK(Static_WebProcessCrashed), NULL);
		g_signal_connect(mWidget, "web-process-terminated", G_CALLBACK(Static_WebProcessTerminated), NULL);
	}
	bool mConnected = false;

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
		
		if (strcmp(newURL, mLastURL.Get()) || webView.mRefresh.Get())
		{
			if (!strcmp(newURL, UIWebView::TerminateURL))
			{
				webkit_web_view_terminate_web_process(WEBKIT_WEB_VIEW(mWidget));
				gtk_widget_queue_draw(mWidget);
			}
			else
				webkit_web_view_load_uri(WEBKIT_WEB_VIEW(mWidget), newURL);

			UIWebView& nonConstWebView = (UIWebView&)webView;
			nonConstWebView.mRefresh.Set(false);

			mLastURL.Set(newURL);
		}
	}

private:
	static void Static_WebViewLoadChanged(WebKitWebView* web_view, WebKitLoadEvent load_event, gpointer user_data)
	{
		const gchar* state = nullptr;
		const gchar* url = nullptr;
		switch(load_event)
		{
		case WEBKIT_LOAD_STARTED:
			state = "WEBKIT_LOAD_STARTED";
			url = webkit_web_view_get_uri(web_view);
			break;
		case WEBKIT_LOAD_REDIRECTED:
			state = "WEBKIT_LOAD_REDIRECTED";
			url = webkit_web_view_get_uri(web_view);
			break;
		case WEBKIT_LOAD_COMMITTED:
			state = "WEBKIT_LOAD_COMMITTED";
			url = webkit_web_view_get_uri(web_view);
			break;
		case WEBKIT_LOAD_FINISHED:
			state = "WEBKIT_LOAD_FINISHED";
			break;
		}

		if (LogEvents)
			printf("Static_WebViewLoadChanged(%s, %s)\n", state, url);
	}

	static gboolean	Static_LoadFailed(WebKitWebView* self, WebKitLoadEvent load_event, gchar* failing_uri, GError* error, gpointer user_data)
	{
		if (LogEvents)
			printf("Static_LoadFailed(%s)\n", failing_uri);

		return FALSE; // propogate
	}

	static gboolean Static_KeyPressed(GtkWidget* self, GdkEventKey* event, gpointer user_data)
	{
		if (LogEvents)
			printf("Static_KeyPressed()\n");

		return FALSE;
	}

	static gboolean Static_WebProcessCrashed(WebKitWebView* web_view)
	{
		if (LogEvents)
			printf("Static_WebProcessCrashed\n");
			
		return FALSE; // propagate event
	}

	static void Static_WebProcessTerminated(WebKitWebView* web_view, WebKitWebProcessTerminationReason reason)
	{
		if (LogEvents)
			printf("Static_WebProcessTerminated %d\n", reason);
	}

private:
	mutable FixedStringPropertyData mLastURL;
};
