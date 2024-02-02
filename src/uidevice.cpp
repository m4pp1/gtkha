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
// GTK setup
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
	uiState.mSlider.mEnabled = false;
}

void UIDevice::CreateUI(GtkWidget* grid, GtkCssProvider* provider, int row, int col, bool gutterMode)
{
	assert(mDevice);
	int deviceID = mDevice->mIDInt;

	UIState uiState;
	UninitFillUIState(uiState);

	{
		GtkWidget* button = gtk_toggle_button_new_with_label(uiState.mButton.mLabel.c_str());
		gtk_widget_set_size_request(button, ButtonWidth, ButtonHeight);
		
		gtk_grid_attach(GTK_GRID(grid), button, col * Device::MaxColumns + 0, row, 1, 1);
		g_signal_connect(button, "clicked", G_CALLBACK(DeviceToggle), GINT_TO_POINTER(deviceID));
		mButton = button;
	}

	if (!gutterMode) // TODO: shouldn't be necessary any more, but pi seems to overflow the window without it
	{
		GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mSlider.mMin, uiState.mSlider.mMax, uiState.mSlider.mStep);
		gtk_scale_set_value_pos(GTK_SCALE(slider), GTK_POS_RIGHT);
		gtk_widget_set_size_request(slider, SliderWidth, SliderHeight);

		if (GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(slider)))
			gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

		gtk_grid_attach(GTK_GRID(grid), slider, col * Device::MaxColumns + 1, row, 1, 1);
		g_signal_connect(slider, "value-changed", G_CALLBACK(DeviceSetValue), GINT_TO_POINTER(deviceID));
		mSlider = slider;
	}

	WriteStateToUI(uiState);
}

//
// PostCreate: workaround that we can't hide things during CreateU() as gtk will stomp on it by the required gtk_widget_show_all()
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
// UIState <-> GTK
//

void UIDevice::ReadStateFromUI(UIState& uiState)
{
	if (mButton)
	{
		uiState.mButton.mEnabled = gtk_widget_get_sensitive(mButton);
		uiState.mButton.mPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mButton));
	}

	if (mSlider)
	{
		uiState.mSlider.mEnabled = gtk_widget_get_sensitive(mSlider);
		uiState.mSlider.mVisible = gtk_widget_get_visible(mSlider);
		uiState.mSlider.mValue = gtk_range_get_value(GTK_RANGE(mSlider));

		// since WriteStateToUI() is now using gtk_set_range, 
		// then we need to populate uiState.mMin etc, however there is no gtk_range_get_range()
		GtkAdjustment* adjustment = gtk_range_get_adjustment(GTK_RANGE(mSlider));
		uiState.mSlider.mMin = gtk_adjustment_get_lower(adjustment);
		uiState.mSlider.mMax = gtk_adjustment_get_upper(adjustment);
		uiState.mSlider.mStep = gtk_adjustment_get_step_increment(adjustment);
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
		gtk_widget_set_sensitive(mButton, uiState.mButton.mEnabled);
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mButton), uiState.mButton.mPressed);
		gtk_button_set_label(GTK_BUTTON(mButton), uiState.mButton.mLabel.c_str());
	}

	if (mSlider)
	{
		gtk_widget_set_sensitive(mSlider, uiState.mSlider.mEnabled);
		gtk_widget_set_visible(mSlider, uiState.mSlider.mVisible);
		#if 1
		GtkAdjustment* adjustment = gtk_range_get_adjustment(GTK_RANGE(mSlider));
		gtk_adjustment_set_lower(adjustment, uiState.mSlider.mMin);
		gtk_adjustment_set_upper(adjustment, uiState.mSlider.mMax);
		gtk_adjustment_set_step_increment(adjustment, uiState.mSlider.mStep); // isn't working
		#else
		// TODO: step
		gtk_range_set_range(GTK_RANGE(mSlider), uiState.mMin, uiState.mMax);
		#endif
		gtk_range_set_value(GTK_RANGE(mSlider), uiState.mSlider.mValue);
	}

	gInCallback = false;
}

//
// GTK callbacks
//

void UIDevice::DeviceCommon(GtkWidget *widget, gpointer data, DeviceMessage::Event event)
{
	if (gInCallback)
		return;

	// explicitly checking pointers is weird, but
	// the mIDInt was only unique by hackery in the first place
	UIDevice* uiDeviceToUpdate = nullptr;
	for(UIDevice* uiDevice : gUIDevices)
		if (uiDevice->OwnsWidget(widget))
			uiDeviceToUpdate = uiDevice;
	assert(uiDeviceToUpdate);

	Device* device = uiDeviceToUpdate->mDevice;
	MessageHandler* handler = device->mHandler;

	// prepare genenric message
	DeviceMessage* message = new DeviceMessage;
	message->mHandler = handler;
	message->mDevice = device;
	message->mEventType = event;

	// read widget states
	UIState uiState;
	uiState.mButton.mLabel = uiDeviceToUpdate->mFriendlyName;
	uiDeviceToUpdate->ReadStateFromUI(uiState);

	// update device state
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

	// update widget states
	uiDeviceToUpdate->WriteStateToUI(uiState);

	// queue message, will ultimately call Source::Worker_HandleMessage()
	Worker::Static_QueueMessage(message);
}

void UIDevice::DeviceToggle(GtkWidget *widget, gpointer data)
{
	DeviceCommon(widget, data, DeviceMessage::Event::EnableClicked);
}

void UIDevice::DeviceSetValue(GtkWidget* widget, gpointer data)
{
	if (!gInCallback)
	{
		float value = gtk_range_get_value(GTK_RANGE(widget));
		printf("device_setvalue(%d) %.02f (%d)\n", (intptr_t)data, value, gInCallback);
	}

	DeviceCommon(widget, data, DeviceMessage::Event::ValueChanged);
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
// refresh
//

void UIDevice::Static_RefreshStarted()
{
	for(UIDevice* uiDevice : gUIDevices)
		uiDevice->SetRefreshing(true);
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
		uiDevice->SetRefreshing(false);
}
