#include "uidevice.h"
#include "sources/source.h"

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

std::vector<UIDevice> gEnabledDevices;
bool UIDevice::gInCallback;

//
// Creation
//

void UIDevice::Static_AddUninitDevice(Device* device, bool manualTick, const std::string& label, Page page)
{
	gEnabledDevices.push_back(UIDevice(device, manualTick, label, page));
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

void UIDevice::Static_CreateUIForPage(GtkWidget* grid, GtkCssProvider* provider, const Page page)
{
	int row[Device::MaxColumns];
	memset(row, 0, sizeof(row));

	for(UIDevice& enabledDevice : gEnabledDevices)
	{
		Page devicePage = enabledDevice.mPage;
		if (devicePage != page)
			continue;

		int deviceColumn = enabledDevice.mDevice->mColumn;
		enabledDevice.CreateUI(grid, row[deviceColumn], deviceColumn);

		GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(enabledDevice.mSlider));
		gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

		row[deviceColumn]++;
	}
}

void UIDevice::CreateUI(GtkWidget* grid, int row, int col)
{
	assert(mDevice);
	int deviceID = mDevice->mIDInt; // note for LAZY_START this is 0 :(

	UIState uiState;
	uiState.mText = mFriendlyName;
	#ifdef LAZY_START
	// no point calling GetState() as it won't be inited
	// the min and max won't be correct either, we'll have to fix after
	// we'll just fill some dummies in for now, ideally we'd have an EnableButtonEnabled
	uiState.mEnableButtonEnabled = false;
	uiState.mEnableButtonPressed = false;
	uiState.mValueSliderEnabled = false;
	uiState.mValueSliderVisible = true;
	uiState.mValue = 0;
	#else
	mDevice->GetUIState(uiState);
	#endif

	{
		GtkWidget* button = gtk_toggle_button_new_with_label(uiState.mText.c_str());
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		gtk_grid_attach(GTK_GRID(grid), button, col * Device::MaxColumns + 0, row, 1, 1);
		g_signal_connect(button, "clicked", G_CALLBACK(device_toggle), GINT_TO_POINTER(deviceID));
		mButton = button;
	}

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

void UIDevice::AttachUI(GtkWidget* button, GtkWidget* slider)
{
	assert(mDevice);
	int deviceID = mDevice->mIDInt;

	UIState uiState;
	uiState.mText = mFriendlyName;
	mDevice->GetUIState(uiState);

	{
		assert(button);
		gtk_button_set_label(GTK_BUTTON(button), uiState.mText.c_str());
		g_signal_connect(button, "clicked", G_CALLBACK(device_toggle), GINT_TO_POINTER(deviceID));
		mButton = button;
	}

	{
		assert(slider);

		#if 1
		// idk if this is enough to update the range, it certainly doesn't set the step
		// gtk_scale_new_with_range() calls: adj = gtk_adjustment_new (min, min, max, step, 10 * step, 0);
		gtk_range_set_range(GTK_RANGE(slider), uiState.mMin, uiState.mMax);
		#else
		GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mMin, uiState.mMax, uiState.mStep);
		#endif

		gtk_widget_set_size_request(slider, SliderWidth, SliderHeight);
		g_signal_connect(slider, "value-changed", G_CALLBACK(device_setvalue), GINT_TO_POINTER(deviceID));
		mSlider = slider;
	}

	WriteStateToUI(uiState);
}

//
// UIState <-> GTK
//

void UIDevice::ReadStateFromUI(UIState& uiState)
{
	uiState.mEnableButtonEnabled = gtk_widget_get_sensitive(mButton);
	uiState.mEnableButtonPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mButton));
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
	gtk_widget_set_sensitive(mButton, uiState.mEnableButtonEnabled);
	gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mButton), uiState.mEnableButtonPressed);
	gtk_button_set_label(GTK_BUTTON(mButton), uiState.mText.c_str());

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

//
// devices which don't need to use the worker thread refresh mechanism to update their state
// as they update fast enough for synchronous to be acceptable (i hope :P)
//

void UIDevice::Static_ManualTick()
{
	for(UIDevice& enabledDevice : gEnabledDevices)
	{
		if (enabledDevice.mManualTick) 
		{
			// TODO: this block is custom, but remainder of function is duplicated from Static_RefreshCompleted() and we could share?
			UIDevice* uiDeviceToUpdate = &enabledDevice;
			Device* deviceToUpdate = uiDeviceToUpdate->mDevice;

			// re-fetch the ui state
			UIState uiState;
			uiState.mText = uiDeviceToUpdate->mFriendlyName;
			deviceToUpdate->GetUIState(uiState);

			// apply it
			uiDeviceToUpdate->WriteStateToUI(uiState, true);
		}
	}
}

//
// refresh
//

void UIDevice::Static_RefreshStarted()
{
	// TODO: strictly we only need to do this for those with !mManualTick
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
				assert(uiDeviceToUpdate->mManualTick == false);
				deviceToUpdate->RefreshFrom(*newDevice);

				// re-fetch the ui state
				UIState uiState;
				uiState.mText = uiDeviceToUpdate->mFriendlyName;
				deviceToUpdate->GetUIState(uiState);

				// apply it
				uiDeviceToUpdate->WriteStateToUI(uiState, true);
			}
		}

		// delete the temp device
		delete newDevice;
	}

	for(UIDevice& enabledDevice : gEnabledDevices) // TODO: see comment in Static_RefreshStarted()
		enabledDevice.SetRefreshing(false);
}
