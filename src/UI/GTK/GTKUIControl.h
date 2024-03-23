#pragma once
#include "common.h"
#include "UI/UIControl.h"
#include "UI/UIState.h"
#include <gtk/gtk.h>

struct GtkUIFactoryState;

class GtkUIControl
{
public:
    // TODO: move me
    const int ButtonWidth = 100;
    const int ButtonHeight = 80;

    const int SliderWidth = 200;
    const int SliderHeight = -1;

	GtkUIControl(const GtkUIFactoryState& globals, const UIControl& uiState);
	virtual ~GtkUIControl() {}

	//
	virtual void AttachSignals(void* callbackData) {}
	virtual void ApplyLayout(const UIControl& uiControl, std::vector<UIControl*>& controls) {}
	virtual bool IsContainer() const { return false; }
	void SetNeedsAdd(bool needsAdd) { mNeedsAdd = needsAdd; }
	bool GetNeedsAdd() const { return mNeedsAdd; }

	// copy (our const) gtk state to the (non-const) UIControl
	virtual void Read(UIControl& control) const;

	// copy (const) UIControl to our (non-const) vars
	virtual void Write(const UIControl& control);

	GtkWidget* GetWidget() { return mWidget; }

	struct CallbackData
	{
		UIFactoryState mFactoryState;
		UIControl* mUIControl;
	} mCallbackData;

protected:
	static void Static_SendMessage(GtkWidget* widget, gpointer data)
	{
		const CallbackData* callbackData = (const CallbackData*)data;
		callbackData->mFactoryState.mCallbackFunction(callbackData->mFactoryState.mCallbackParam, callbackData->mUIControl);
	}

	GtkWidget* mWidget;
	bool mNeedsAdd = true;
};
