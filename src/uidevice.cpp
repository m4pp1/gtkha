#include "uidevice.h"
#include "device/sources/source.h"

//
//
//

const int ButtonWidth = 100;
const int ButtonHeight = 80;

const int SliderWidth = 200;
const int SliderHeight = -1;

//
//
//

std::vector<UIDevice*> UIDevice::gUIDevices;
bool UIDevice::gInCallback;

//
// Creation
//

void UIDevice::Static_AddUninitDevice(Device* device, const std::string& label, const Page* page)
{
	gUIDevices.push_back(new UIDevice(device, label, page));
}

void UIDevice::Static_CleanUp()
{
	gUIDevices.clear();
}

//
// GTK control abstractions
// - currently these are created on the fly, but we could keep pointers to these, rather than their GtkWidgets
//

class GtkUIControl
{
public:
	GtkUIControl(const UIControl& uiState)
		: mID(uiState.mID)
	{
	}

	virtual void Read(UIControl& control)
	{
		control.mVisible = gtk_widget_get_visible(mWidget);
		control.mEnabled = gtk_widget_get_sensitive(mWidget);
	}
	virtual void Write(const UIControl& control)
	{
		gtk_widget_set_visible(mWidget, control.mVisible);
		gtk_widget_set_sensitive(mWidget, control.mEnabled);
	}

	GtkWidget* GetWidget() { return mWidget; }
	int GetID() const { return mID; }

protected:
	static void Static_SendMessage(GtkWidget* widget, DeviceMessage::Event event)
	{
		UIDevice::Static_DeviceCommon(widget, event);
	}

	GtkWidget* mWidget;
	int mID;
};

class GtkUIButton : public GtkUIControl
{
public:
	GtkUIButton(GtkWidget* grid, int row, int col, int deviceID, const UIButton& uiState)
		: GtkUIControl(uiState)
	{
		GtkWidget* button = gtk_toggle_button_new_with_label(uiState.mLabel.c_str());
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		
		gtk_grid_attach(GTK_GRID(grid), button, col * Device::MaxColumns + 0, row, 1, 1);
		g_signal_connect(button, "clicked", G_CALLBACK(Static_DeviceToggle), GINT_TO_POINTER(deviceID));
		
		mWidget = button;
	}
	virtual void Read(UIControl& control) override
	{
		UIButton& button = ToButton(control);

		GtkUIControl::Read(button);

		button.mPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mWidget));
	}
	virtual void Write(const UIControl& control) override
	{
		const UIButton& button = ToButton(control);

		GtkUIControl::Write(button);

		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mWidget), button.mPressed);
		gtk_button_set_label(GTK_BUTTON(mWidget), button.mLabel.c_str());
	}
	static void Static_DeviceToggle(GtkWidget *widget, gpointer data)
	{
		Static_SendMessage(widget, DeviceMessage::Event::EnableClicked);
	}
};

class GtkUISlider : public GtkUIControl
{
public:
	GtkUISlider(GtkWidget* grid, int row, int col, int deviceID, const UISlider& uiState, GtkCssProvider* provider)
		: GtkUIControl(uiState)
	{
		GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mMin, uiState.mMax, uiState.mStep);
		gtk_scale_set_value_pos(GTK_SCALE(slider), GTK_POS_RIGHT);
		gtk_widget_set_size_request(slider, SliderWidth, SliderHeight);

		if (GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(slider)))
			gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

		gtk_grid_attach(GTK_GRID(grid), slider, col * Device::MaxColumns + 1, row, 1, 1);
		g_signal_connect(slider, "value-changed", G_CALLBACK(Static_DeviceSetValue), GINT_TO_POINTER(deviceID));
		
		mWidget = slider;
	}

	virtual void Read(UIControl& control) override
	{
		UISlider& slider = ToSlider(control);

		GtkUIControl::Read(slider);
		GtkRange* range = GTK_RANGE(mWidget);

		slider.mValue = gtk_range_get_value(range);

		// since WriteStateToUI() is now using gtk_set_range, 
		// then we need to populate uiState.mMin etc, however there is no gtk_range_get_range()
		GtkAdjustment* adjustment = gtk_range_get_adjustment(range);
		slider.mMin = gtk_adjustment_get_lower(adjustment);
		slider.mMax = gtk_adjustment_get_upper(adjustment);
		slider.mStep = gtk_adjustment_get_step_increment(adjustment);
	}
	virtual void Write(const UIControl& control) override
	{
		const UISlider& slider = ToSlider(control);

		GtkUIControl::Write(slider);
		GtkRange* range = GTK_RANGE(mWidget);

		gtk_range_set_value(range, slider.mValue);

		#if 1
		GtkAdjustment* adjustment = gtk_range_get_adjustment(range);
		gtk_adjustment_set_lower(adjustment, slider.mMin);
		gtk_adjustment_set_upper(adjustment, slider.mMax);
		gtk_adjustment_set_step_increment(adjustment, slider.mStep); // isn't working
		#else
		// TODO: step
		gtk_range_set_range(GTK_RANGE(mSlider), uiState.mMin, uiState.mMax);
		#endif
	}
	static void Static_DeviceSetValue(GtkWidget* widget, gpointer data)
	{
		if (!UIDevice::gInCallback)
		{
			float value = gtk_range_get_value(GTK_RANGE(widget));
			printf("device_setvalue(%d) %.02f (%d)\n", (intptr_t)data, value, UIDevice::gInCallback);
		}

		Static_SendMessage(widget, DeviceMessage::Event::ValueChanged);
	}
};

//
// Setup
//

void UIDevice::Static_CreateUIForPage(GtkWidget* grid, GtkCssProvider* provider, const Page* page, bool gutterMode)
{
	int row[Device::MaxColumns]; // row number for each of the columns
	memset(row, 0, sizeof(row));

	int gutterColumn = 0;
	for(UIDevice* uiDevice : gUIDevices)
	{
		const Page* devicePage = uiDevice->mPage;
		if (devicePage != page)
			continue;

		int colIdx = uiDevice->mDevice->mColumn;
		int rowIdx = row[colIdx];
		if (gutterMode)
		{
			colIdx = gutterColumn;
			rowIdx = 0;
		}

		uiDevice->CreateUI(grid, provider, rowIdx, colIdx, gutterMode);

		if (gutterMode)
			gutterColumn++;
		else
			row[colIdx]++;
	}
}

void UIDevice::UninitFillUIState(UIState& uiState)
{
	// init defaults
	uiState.mButton.mLabel = mFriendlyName;
	uiState.mButton.mEnabled = false;
	uiState.mButton.mPressed = false;
	uiState.mSlider.mEnabled = false;
	uiState.mSlider.mVisible = true;
	uiState.mSlider.mValue = 0;

	// query _some_ state (we're mainly interested in mValueSliderVisible)
	mDevice->GetUIState(uiState);

	// since !mDevice->mValid
	uiState.mButton.mEnabled = false;
	uiState.mButton.mPressed = false;
	uiState.mSlider.mEnabled = false;
	uiState.mSlider.mValue = 0;
}

void UIDevice::CreateUI(GtkWidget* grid, GtkCssProvider* provider, int row, int col, bool gutterMode)
{
	assert(mDevice);
	int deviceID = mDevice->mIDInt;

	UIState uiState;
	UninitFillUIState(uiState);

	assert(mControls.size() == 0);

	{
		mControls.push_back(new GtkUIButton(grid, row, col, deviceID, uiState.mButton));
	}

	if (!gutterMode) // TODO: shouldn't be necessary any more, but pi seems to overflow the window without it #nullslider
	{
		mControls.push_back(new GtkUISlider(grid, row, col, deviceID, uiState.mSlider, provider));
	}

	WriteStateToUI(uiState);
}

//
// PostCreate: workaround that we can't hide things during CreateUI() as gtk will stomp on it by the required gtk_widget_show_all()
//

void UIDevice::Static_PostCreate()
{
	for(UIDevice* uiDevice : gUIDevices)
		uiDevice->PostCreate();
}

void UIDevice::PostCreate()
{
	UIState uiState;
	UninitFillUIState(uiState);
	WriteStateToUI(uiState);
}

//
// (abstract) UIState <-> GTK: called internally in several places
//

GtkUIControl* UIDevice::FindControlWithID(int id)
{
	for(GtkUIControl* control : mControls)
		if (control->GetID() == id)
			return control;

	return nullptr;
}

void UIDevice::ReadStateFromUI(UIState& uiState)
{
	// if we create all controls (see #nullslider) then we can use each mID as an index into mControls[]
	if (GtkUIControl* button = FindControlWithID(uiState.mButton.mID))
		button->Read(uiState.mButton);
	if (GtkUIControl* slider = FindControlWithID(uiState.mSlider.mID))
		slider->Read(uiState.mSlider);
}

void UIDevice::WriteStateToUI(const UIState& uiState, bool isRefresh)
{
	if (Refresh_SetChangedAndCheckCanApply(isRefresh))
	{
		gInCallback = true;

		if (GtkUIControl* button = FindControlWithID(uiState.mButton.mID))
			button->Write(uiState.mButton);
		if (GtkUIControl* slider = FindControlWithID(uiState.mSlider.mID))
			slider->Write(uiState.mSlider);

		gInCallback = false;
	}
}

//
// Relay events from Gtk to a UIDevice
//

void UIDevice::Static_DeviceCommon(GtkWidget *widget, DeviceMessage::Event event)
{
	if (gInCallback)
		return;

	for(UIDevice* uiDevice : gUIDevices)
		if (uiDevice->ProcessEvent(widget, event))
			return;

	assert(false); // failed to find a device to process event
}

bool UIDevice::OwnsWidget(GtkWidget* widget) const
{
	for(GtkUIControl* control : mControls)
		if (control->GetWidget() == widget)
			return true;

	return false;
}

bool UIDevice::ProcessEvent(GtkWidget* widget, DeviceMessage::Event event)
{
	if (OwnsWidget(widget))
	{
		Device* device = mDevice;
		MessageHandler* handler = device->mHandler;

		// prepare genenric message
		DeviceMessage* message = new DeviceMessage;
		message->mHandler = handler;
		message->mDevice = device;
		message->mEventType = event;

		// read Gtk state into abstract UIState
		UIState uiState;
		uiState.mButton.mLabel = mFriendlyName;
		ReadStateFromUI(uiState);

		// pass UIState to Device to update its internal state and abstract UIState
		switch(event)
		{
		case DeviceMessage::Event::EnableClicked:
			message->mEventParam.b = uiState.mButton.mPressed;
			device->EnabledClicked(uiState, *message);
			break;

		case DeviceMessage::Event::ValueChanged:
			message->mEventParam.f = uiState.mSlider.mValue;
			device->ValueChanged(uiState, *message);
			break;
		}

		// write updated UIState back to Gtk
		WriteStateToUI(uiState);

		// queue message, will ultimately call Source::Worker_HandleMessage()
		Worker::Static_QueueMessage(message);

		return true;
	}

	return false;
}

void UIDevice::RefreshUIFromDevice()
{
	// re-fetch the ui state
	UIState uiState;
	uiState.mButton.mLabel = mFriendlyName;
	mDevice->GetUIState(uiState);

	// apply it
	WriteStateToUI(uiState, true);
}

//
// fiddly refresh logic
//

void UIDevice::Static_RefreshStarted()
{
	for(UIDevice* uiDevice : gUIDevices)
		uiDevice->mRefreshing = true;
}

bool UIDevice::Refresh_SetChangedAndCheckCanApply(bool isRefresh)
{
	if (!isRefresh)
	{
		// if this message isn't from the refresh system (it's from the ui)
		// and refresh in progress, mark to ignore the refresh data when it comes in
		if (mRefreshing)
			mChangedSinceRefresh = true;
	}
	else // else (it is a refresh)
	{
		// and we're receiving stale data
		if (mChangedSinceRefresh)
		{
			// clear the flag and abort
			mChangedSinceRefresh = false;
			return false;
		}
	}

	return true;
}

void UIDevice::Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid)
{
	for(Device* newDevice : newDevices)
	{
		if (isValid)
		{
			// if this is a known device
			UIDevice* uiDeviceToUpdate = nullptr;
			for(UIDevice* uiDevice : gUIDevices)
				if (newDevice->mIniID == uiDevice->mDevice->mIniID)
					uiDeviceToUpdate = uiDevice;

			if (uiDeviceToUpdate)
			{
				/*printf("updating device!\n");*/

				// tell the source to update the devices state from the new state
				Device* deviceToUpdate = uiDeviceToUpdate->mDevice;
				deviceToUpdate->RefreshFrom(*newDevice);

				// update the ui from the updated device
				uiDeviceToUpdate->RefreshUIFromDevice();
			}
		}

		// delete the temp device
		delete newDevice;
	}

	for(UIDevice* uiDevice : gUIDevices)
		uiDevice->mRefreshing = false;
}
