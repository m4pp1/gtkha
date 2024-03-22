#pragma once
#include "common.h"
#include "Device/Device.h"
#include "Device/UIControl.h"
#include "Device/UIState.h"

// avoid including gtk.h
typedef struct _GtkWidget      GtkWidget;
typedef struct _GtkCssProvider GtkCssProvider;

struct GtkGlobals
{
	GtkWidget* mParent;
	GtkCssProvider* mProvider;
};

class GtkUIControl
{
public:
    // TODO: move me
    const int ButtonWidth = 100;
    const int ButtonHeight = 80;

    const int SliderWidth = 200;
    const int SliderHeight = -1;

    //
    typedef void (*TCallback)(GtkWidget* widget, int propertyID);
    static TCallback gCallback;

	GtkUIControl(const GtkGlobals& globals, const UIControl& uiState)
	{
	}

	virtual ~GtkUIControl() {}

	//
	virtual void ApplyLayout(const UIControl& uiControl, std::vector<GtkUIControl*>& nativeControls) {}
	virtual bool IsContainer() const { return false; }
	void SetNeedsAdd(bool needsAdd) { mNeedsAdd = needsAdd; }
	bool GetNeedsAdd() const { return mNeedsAdd; }

	// copy (our const) gtk state to the (non-const) UIControl
	virtual void Read(UIControl& control) const;

	// copy (const) UIControl to our (non-const) vars
	virtual void Write(const UIControl& control);

	GtkWidget* GetWidget() { return mWidget; }

protected:
	static void Static_SendMessage(GtkWidget* widget, int data)
	{
        assert(gCallback);
        gCallback(widget, data);
	}

	GtkWidget* mWidget;
	bool mNeedsAdd = true;
};
