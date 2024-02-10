#include "LiveDevice.h"
#include "Device/Sources/Source.h"
#include "Device/DeviceMessage.h"
#include "GTK/GTKUIButton.h"
#include "GTK/GTKUISlider.h"

//
//
//

std::vector<LiveDevice*> LiveDevice::gLiveDevices;
bool LiveDevice::gInCallback;

//
// Creation
//

void LiveDevice::Static_AddUninitDevice(Device* device, const std::string& label, const Page* page)
{
	gLiveDevices.push_back(new LiveDevice(device, label, page));
}

LiveDevice::LiveDevice(Device* device, const std::string& friendlyName, const Page* page)
	: mDevice(device)
	, mFriendlyName(friendlyName)
	, mPage(page)
	, mDeviceUI(device->mOwner->CreateDeviceUI(device))
	, mUIState(device->mPropertyDefs)
{
}

//
//
//

void LiveDevice::Static_CleanUp()
{
	gLiveDevices.clear();
}

LiveDevice::~LiveDevice()
{
	delete mDevice;
}

//
// Setup
//

void LiveDevice::Static_Init()
{
	GtkUIControl::gCallback = Static_DeviceCommon;
}

void LiveDevice::Static_CreateUIForPage(const GtkGlobals& globals, const Page* page, bool gutterMode)
{
	int row[Device::MaxColumns]; // row number for each of the columns
	memset(row, 0, sizeof(row));

	int gutterColumn = 0;
	for(LiveDevice* liveDevice : gLiveDevices)
	{
		const Page* devicePage = liveDevice->mPage;
		if (devicePage != page)
			continue;

		int colIdx = liveDevice->mDevice->mColumn;
		int rowIdx = row[colIdx];
		if (gutterMode)
		{
			colIdx = gutterColumn;
			rowIdx = 0;
		}

		liveDevice->CreateUI(globals, rowIdx, colIdx, gutterMode);

		if (gutterMode)
			gutterColumn++;
		else
			row[colIdx]++;
	}
}

void LiveDevice::UninitFillUIState(UIState& uiState)
{
	// init defaults should be redundant; currently UIControl derived types init their members
	// but tbh
	// - nothing in UIState should *read* the UIState
	// - everything in UIState should be initialized by the call (we could confirm this)

	// query _some_ state (we're mainly interested in mValueSliderVisible)
	mDeviceUI->GetUIState(uiState);

	// clear bulk of state, since !mDevice->mValid
	// this hopefully means we can avoid several mValid checks in GetUIState() implementations
	for(UIControl* control : mUIState.mControls)
	{
		control->mEnabled = false;

		switch(control->mType)
		{
		case EControlType::ToggleButton:
			ToToggleButton(*control).mPressed = false;
			break;
		case EControlType::Slider:
			ToSlider(*control).mValue = 0;
			break;
		}
	}
}

void LiveDevice::CreateUI(const GtkGlobals& globals, int row, int col, bool gutterMode)
{
	assert(mDevice);

	// Create abstract controls
	mDeviceUI->CreateUIControls(mUIState);

	// Get initial UIState
	UninitFillUIState(mUIState);

	// Create native controls
	assert(mNativeControls.size() == 0);
	for(size_t id = 0; id < mUIState.mControls.size(); ++id)
	{
		const UIControl* uiControl = mUIState.mControls[id];
		GtkUIControl* nativeControl = nullptr;

		switch(uiControl->mType)
		{
		case EControlType::ToggleButton:
			nativeControl = new GtkUIToggleButton(globals, row, col, id, ToButton(*uiControl));
			break;

		case EControlType::Button:
			nativeControl = new GtkUIButton(globals, row, col, id, ToButton(*uiControl));
			break;

		case EControlType::Slider:
			if (gutterMode) // TODO: shouldn't be necessary any more, but pi seems to overflow the window without it #nullslider
				continue;

			nativeControl = new GtkUISlider(globals, row, col, id, ToSlider(*uiControl));
			break;
		}

		assert(nativeControl);
		mNativeControls.push_back(nativeControl);
	}

	// Write UIState to native controls
	WriteStateToUI(mUIState);
}

//
// PostCreate: workaround that we can't hide things during CreateUI() as gtk will stomp on it by the required gtk_widget_show_all()
//

void LiveDevice::Static_PostCreate()
{
	for(LiveDevice* liveDevice : gLiveDevices)
		liveDevice->PostCreate();
}

void LiveDevice::PostCreate()
{
	// no point updating the state, just re-apply it
	WriteStateToUI(mUIState);
}

//
// (abstract) UIState <-> GTK: called internally in several places
//

void LiveDevice::ReadStateFromUI(UIState& uiState)
{
	for(size_t id = 0; id < mNativeControls.size(); ++id)
	{
		UIControl* control = uiState.mControls[id];
		const GtkUIControl* nativeControl = mNativeControls[id];

		nativeControl->Read(*control);
	}
}

void LiveDevice::WriteStateToUI(const UIState& uiState, bool isRefresh)
{
	if (Refresh_SetChangedAndCheckCanApply(isRefresh))
	{
		gInCallback = true;

		for(size_t id = 0; id < mNativeControls.size(); ++id)
		{
			const UIControl* control = uiState.mControls[id];
			GtkUIControl* nativeControl = mNativeControls[id];

			nativeControl->Write(*control);
		}

		gInCallback = false;
	}
}

//
// Relay events from Gtk to a LiveDevice
//

void LiveDevice::Static_DeviceCommon(GtkWidget *widget, int propertyID)
{
	if (gInCallback)
		return;

	for(LiveDevice* liveDevice : gLiveDevices)
		if (liveDevice->OwnsWidget(widget))
		{
			liveDevice->ProcessEvent(propertyID);
			return;
		}

	assert(false); // failed to find a device to process event
}

bool LiveDevice::OwnsWidget(GtkWidget* widget) const
{
	for(GtkUIControl* control : mNativeControls)
		if (control->GetWidget() == widget)
			return true;

	return false;
}

void LiveDevice::ProcessEvent(int propertyID)
{
	MessageHandler* handler = mDevice->mOwner;

	// prepare genenric message
	DeviceMessage* message = new DeviceMessage;
	message->mHandler = handler;
	message->mDevice = mDevice;
	message->mChangedPropID = propertyID;

	// read Gtk state into abstract UIState
	ReadStateFromUI(mUIState);

	// notify Device of UIState change, so it can
	// - read modified state
	// - update any other elements as needed
	// - update associatied properties
	// - if required, change DeviceMessage
	mDeviceUI->UIStateChanged(propertyID, mUIState, *message);

	// write updated UIState back to Gtk
	WriteStateToUI(mUIState);

	// queue message, will ultimately call Source::Worker_HandleMessage()
	Worker::Static_QueueMessage(message);
}

//
// fiddly refresh logic
//

void LiveDevice::Static_RefreshStarted()
{
	for(LiveDevice* liveDevice : gLiveDevices)
		liveDevice->mRefreshing = true;
}

bool LiveDevice::Refresh_SetChangedAndCheckCanApply(bool isRefresh)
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

void LiveDevice::Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid)
{
	for(Device* newDevice : newDevices)
	{
		if (isValid)
		{
			// if this is a known device
			LiveDevice* liveDeviceToUpdate = nullptr;
			for(LiveDevice* liveDevice : gLiveDevices)
				if (newDevice->mIniID == liveDevice->mDevice->mIniID)
					liveDeviceToUpdate = liveDevice;

			if (liveDeviceToUpdate)
			{
				/*printf("updating device!\n");*/

				// tell the source to update the devices state from the new state
				Device* deviceToUpdate = liveDeviceToUpdate->mDevice;
				deviceToUpdate->RefreshFrom(*newDevice);

				// update the ui from the updated device
				liveDeviceToUpdate->RefreshUIFromDevice();
			}
		}

		// delete the temp device
		delete newDevice;
	}

	for(LiveDevice* liveDevice : gLiveDevices)
		liveDevice->mRefreshing = false;
}

void LiveDevice::RefreshUIFromDevice()
{
	// re-fetch the ui state from the device
	mDeviceUI->GetUIState(mUIState);

	// apply it to the gtk ui
	WriteStateToUI(mUIState, true);
}
