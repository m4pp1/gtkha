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

std::vector<UIDevice> gEnabledDevices; // TODO: stop using this name :P
bool UIDevice::gInCallback;

//
// Creation
//

void UIDevice::Static_AddUninitDevice(Device* device, const std::string& label, const Page* page)
{
	gEnabledDevices.push_back(UIDevice(device, label, page));
}

void UIDevice::Static_CleanUp()
{
	for(UIDevice& enabledDevice : gEnabledDevices)
		delete enabledDevice.mDevice;

	gEnabledDevices.clear();
}

//
// GTK setup
//

void UIDevice::Static_CreateUIForPage(GtkWidget* grid, GtkCssProvider* provider, const Page* page, bool gutterMode)
{
	int row[Device::MaxColumns]; // row number for each of the columns
	memset(row, 0, sizeof(row));

	int gutterColumn = 0;
	for(UIDevice& enabledDevice : gEnabledDevices)
	{
		const Page* devicePage = enabledDevice.mPage;
		if (devicePage != page)
			continue;

		int colIdx = enabledDevice.mDevice->mColumn;
		int rowIdx = row[colIdx];
		if (gutterMode)
		{
			colIdx = gutterColumn;
			rowIdx = 0;
		}

		enabledDevice.CreateUI(grid, rowIdx, colIdx, gutterMode);

		if (enabledDevice.mSlider) // TODO: tbh this code should be in CreateUI()
		{
			GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(enabledDevice.mSlider));
			gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
		}

		if (gutterMode)
			gutterColumn++;
		else
			row[colIdx]++;
	}
}

void UIDevice::uninit_fill(UIState& uiState)
{
	// init defaults
	uiState.mText = mFriendlyName;
	uiState.mEnableButtonEnabled = false;
	uiState.mEnableButtonPressed = false;
	uiState.mValueSliderEnabled = false;
	uiState.mValueSliderVisible = true;
	uiState.mValue = 0;

	// query _some_ state (we're mainly interested in mValueSliderVisible)
	mDevice->GetUIState(uiState);

	// since !mDevice->mValid
	uiState.mEnableButtonEnabled = false;
	uiState.mValueSliderEnabled = false;
}

void UIDevice::CreateUI(GtkWidget* grid, int row, int col, bool gutterMode)
{
	assert(mDevice);
	int deviceID = mDevice->mIDInt;

	UIState uiState;
	uninit_fill(uiState);

	{
		GtkWidget* button = gtk_toggle_button_new_with_label(uiState.mText.c_str());
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		gtk_grid_attach(GTK_GRID(grid), button, col * Device::MaxColumns + 0, row, 1, 1);
		g_signal_connect(button, "clicked", G_CALLBACK(device_toggle), GINT_TO_POINTER(deviceID));
		mButton = button;
	}

	if (gutterMode)
	{
		// TODO: it should be possible for this to happen without this check as we want the same behaviour outside gutterMode anyway.
		// it's desirable (at least) for reader derived types (toggles, buttons) to have no slider.
		// since we setup UIState above, it feels like we should be able to make Device ui state query 
		// to see if we'll *ever* need a slider
		// i don't think i've considered this being called on an uninitialised device currently
	}
	else
	{
		GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mMin, uiState.mMax, uiState.mStep);
		gtk_scale_set_value_pos(GTK_SCALE(slider), GTK_POS_RIGHT);
		gtk_widget_set_size_request(slider, SliderWidth, SliderHeight);
		gtk_grid_attach(GTK_GRID(grid), slider, col * Device::MaxColumns + 1, row, 1, 1);
		g_signal_connect(slider, "value-changed", G_CALLBACK(device_setvalue), GINT_TO_POINTER(deviceID));
		mSlider = slider;
	}

	WriteStateToUI(uiState);
}

//
// PostCreate: workaround that we can't hide things during CreateU() as gtk will stomp on it by the required gtk_widget_show_all()
//

void UIDevice::Static_PostCreate()
{
	for(UIDevice& enabledDevice : gEnabledDevices)
		enabledDevice.PostCreate();
}

void UIDevice::PostCreate()
{
	UIState uiState;
	uninit_fill(uiState);
	WriteStateToUI(uiState);
}

//
// UIState <-> GTK
//

void UIDevice::ReadStateFromUI(UIState& uiState)
{
	if (mButton)
	{
		uiState.mEnableButtonEnabled = gtk_widget_get_sensitive(mButton);
		uiState.mEnableButtonPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mButton));
	}

	if (mSlider)
	{
		uiState.mValueSliderEnabled = gtk_widget_get_sensitive(mSlider);
		uiState.mValueSliderVisible = gtk_widget_get_visible(mSlider);
		uiState.mValue = gtk_range_get_value(GTK_RANGE(mSlider));

		// since WriteStateToUI() is now using gtk_set_range, 
		// then we need to populate uiState.mMin etc, however there is no gtk_range_get_range()
		GtkAdjustment* adjustment = gtk_range_get_adjustment(GTK_RANGE(mSlider));
		uiState.mMin = gtk_adjustment_get_lower(adjustment);
		uiState.mMax = gtk_adjustment_get_upper(adjustment);
		uiState.mStep = gtk_adjustment_get_step_increment(adjustment);
	}
}

void UIDevice::SetRefreshing(bool refreshing)
{
	mRefreshing = refreshing;
}

void UIDevice::WriteStateToUI(const UIState& uiState, bool isRefresh)
{
	#if 0
	printf("WriteStateToUI(%d", mDevice->mIDInt);
	if (
		mDevice->mIDInt == 103 ||			// int assigned during startup
		mDevice->mIDInt == -107424449) // hash of device name
	{
		printf(" %.02f .. %.02f step %.02f", uiState.mMin, uiState.mMax, uiState.mStep);
	}
	printf(")\n");
	#endif

	if (!isRefresh)
	{
		// if this message isn't from the refresh system (it's from the ui)
		// and refresh in progress, mark to ignore the refresh data when it comes in
		if (mRefreshing)
			mChangedSinceRefresh = true;
	}
	else
	{
		// else if it is a refresh, and it's stale data
		if (mChangedSinceRefresh)
		{
			// clear the flag and abort
			mChangedSinceRefresh = false;
			return;
		}
	}

	gInCallback = true;

	if (mButton)
	{
		gtk_widget_set_sensitive(mButton, uiState.mEnableButtonEnabled);
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mButton), uiState.mEnableButtonPressed);
		gtk_button_set_label(GTK_BUTTON(mButton), uiState.mText.c_str());
	}

	if (mSlider)
	{
		gtk_widget_set_sensitive(mSlider, uiState.mValueSliderEnabled);
		gtk_widget_set_visible(mSlider, uiState.mValueSliderVisible);
		#if 1
		GtkAdjustment* adjustment = gtk_range_get_adjustment(GTK_RANGE(mSlider));
		gtk_adjustment_set_lower(adjustment, uiState.mMin);
		gtk_adjustment_set_upper(adjustment, uiState.mMax);
		gtk_adjustment_set_step_increment(adjustment, uiState.mStep); // isn't working
		#else
		// TODO: step
		gtk_range_set_range(GTK_RANGE(mSlider), uiState.mMin, uiState.mMax);
		#endif
		gtk_range_set_value(GTK_RANGE(mSlider), uiState.mValue);
	}

	gInCallback = false;
}

//
// GTK callbacks
//

void UIDevice::device_common(GtkWidget *widget, gpointer data, DeviceMessage::Event event)
{
	if (gInCallback)
		return;

	// explicitly checking pointers is weird, but
	// the mIDInt was only unique by hackery in the first place
	UIDevice* enabledDevice = nullptr;
	for(UIDevice& uiDevice : gEnabledDevices)
		if (uiDevice.mButton == widget || uiDevice.mSlider == widget)
			enabledDevice = &uiDevice;
	assert(enabledDevice);

	Device* device = enabledDevice->mDevice;
	MessageHandler* handler = device->mHandler;

	// prepare genenric message
	DeviceMessage* message = new DeviceMessage;
	message->mHandler = handler;
	message->mDevice = device;
	message->mEventType = event;

	// read widget states
	UIState uiState;
	uiState.mText = enabledDevice->mFriendlyName;
	enabledDevice->ReadStateFromUI(uiState);

	// update device state
	switch(event)
	{
	case DeviceMessage::Event::EnableClicked:
		message->mEventParam.b = uiState.mEnableButtonPressed;
		device->EnabledClicked(uiState, *message);
		break;

	case DeviceMessage::Event::ValueChanged:
		message->mEventParam.f = uiState.mValue;
		device->ValueChanged(uiState, *message);
		break;
	}

	// update widget states
	enabledDevice->WriteStateToUI(uiState);

	// queue message, will ultimately call Source::Worker_HandleMessage()
	Worker::QueueMessage(message);
}

void UIDevice::device_toggle(GtkWidget *widget, gpointer data)
{
	device_common(widget, data, DeviceMessage::Event::EnableClicked);
}

void UIDevice::device_setvalue(GtkWidget* widget, gpointer data)
{
	if (!gInCallback)
	{
		float value = gtk_range_get_value(GTK_RANGE(widget));
		printf("device_setvalue(%d) %.02f (%d)\n", (intptr_t)data, value, gInCallback);
	}

	device_common(widget, data, DeviceMessage::Event::ValueChanged);
}

void UIDevice::RefreshUIFromDevice()
{
	// re-fetch the ui state
	UIState uiState;
	uiState.mText = mFriendlyName;
	mDevice->GetUIState(uiState);

	// apply it
	WriteStateToUI(uiState, true);
}

//
// refresh
//

void UIDevice::Static_RefreshStarted()
{
	for(UIDevice& enabledDevice : gEnabledDevices)
		enabledDevice.SetRefreshing(true);
}

void UIDevice::Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid)
{
	for(Device* newDevice : newDevices)
	{
		if (isValid)
		{
			// if this is a known device
			UIDevice* uiDeviceToUpdate = nullptr;
			for(UIDevice& uiDevice : gEnabledDevices)
				if (newDevice->mIniID == uiDevice.mDevice->mIniID)
					uiDeviceToUpdate = &uiDevice;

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

	for(UIDevice& enabledDevice : gEnabledDevices)
		enabledDevice.SetRefreshing(false);
}
