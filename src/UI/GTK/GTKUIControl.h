#pragma once
#include "common.h"
#include "UI/GTK/GTKUIFactory.h"
#include <gtk/gtk.h>

struct GtkUIFactoryState;

class GtkUIControl : public UIControlImpl
{
public:
	GtkUIControl(const GtkUIFactoryState& globals, const UIControl& uiState);
	virtual ~GtkUIControl() {}

	//
	void SetCallbackData(UIControl* control, const UIFactory::CallbackData& callbackData)
	{
		mCallbackData.mCallbackFunction = callbackData.mCallbackFunction;
		mCallbackData.mCallbackParam = callbackData.mCallbackParam;
		mCallbackData.mUIControl = control;
	}
	virtual void ConnectSignals(void* callbackData) {}
	virtual void ApplyLayout(const UIControl& uiControl);
	virtual bool IsContainer() const { return false; }
	void SetNeedsAdd(bool needsAdd) { mNeedsAdd = needsAdd; }
	bool GetNeedsAdd() const { return mNeedsAdd; }
	virtual void PostAttach()
	{
		// ensure widgets are realized
		// fixes crash in MPVPlayerModule::OnPageChanged() -> MediaHostUILayoutNode::GetWindowID() -> GtkUIMain::GetWindowID() -> gtk_widget_get_realized() assert
		// when mpv was focussed by a web request triggered via MediaModule::Respond() before the page had been visited and while the screen was blanked.
		gtk_widget_realize(mWidget);
	}

	// copy (our const) gtk state to the (non-const) UIControl
	virtual void CopyNativeToUIControl(UIControl& control) const;

	// copy (const) UIControl to our (non-const) vars
	virtual void CopyUIControlToNative(const UIControl& control);

	GtkWidget* GetWidget() { return mWidget; }

	void DebugLogDimensions();

	struct GtkCallbackData : UIFactory::CallbackData
	{
		UIControl* mUIControl;
	} mCallbackData;

	static bool gCallbackEnabled;

protected:
	static void Static_SendMessage(GtkWidget* widget, gpointer data)
	{
		if (gCallbackEnabled)
		{
			const GtkCallbackData* callbackData = (const GtkCallbackData*)data;
			callbackData->mCallbackFunction(callbackData->mCallbackParam, callbackData->mUIControl);
		}
	}

	GtkWidget* mWidget;
	bool mNeedsAdd = true;
};
