#include "uidevice.h"
#include "device/sources/source.h"
#include "gtk/gtkuibutton.h"
#include "gtk/gtkuislider.h"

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

UIDevice::UIDevice(Device* device, const std::string& friendlyName, const Page* page)
	: mDevice(device)
	, mFriendlyName(friendlyName)
	, mPage(page)
	, mUIState(device->mProperties)
{
}

//
//
//

void UIDevice::Static_CleanUp()
{
	gUIDevices.clear();
}

UIDevice::~UIDevice()
{
	delete mDevice;
}

//
// Setup
//

void UIDevice::Static_Init()
{
	GtkUIControl::gCallback = Static_DeviceCommon;
}

void UIDevice::Static_CreateUIForPage(const GtkGlobals& globals, const Page* page, bool gutterMode)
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

		uiDevice->CreateUI(globals, rowIdx, colIdx, gutterMode);

		if (gutterMode)
			gutterColumn++;
		else
			row[colIdx]++;
	}
}

void UIDevice::UninitFillUIState(UIState& uiState)
{
    UIButton& uiButton = uiState.GetButton(Device::EPropID::Enabled);
    UISlider& uiSlider = uiState.GetSlider(Device::EPropID::Value);

	// init defaults
	uiButton.mLabel = mFriendlyName;
	uiButton.mEnabled = false;
	uiButton.mPressed = false;
	uiSlider.mEnabled = false;
	uiSlider.mVisible = true;
	uiSlider.mValue = 0;

	// query _some_ state (we're mainly interested in mValueSliderVisible)
	mDevice->GetUIState(uiState);

	// clear bulk of state, since !mDevice->mValid
	// this hopefully means we can avoid several mValid checks in GetUIState() implementations
	for(UIControl* control : mUIState.mControls)
	{
		control->mEnabled = false;

		switch(control->mType)
		{
		case EControlType::Button:
			ToButton(*control).mPressed = false;
			break;
		case EControlType::Slider:
			ToSlider(*control).mValue = 0;
			break;
		}
	}
}

void UIDevice::CreateUI(const GtkGlobals& globals, int row, int col, bool gutterMode)
{
	assert(mDevice);
	int deviceID = mDevice->mIDInt;

	// Get initial UIState
	UninitFillUIState(mUIState);

	// Create native controls
	assert(mNativeControls.size() == 0);
	int id = 0;
	for(const UIControl* uiControl : mUIState.mControls)
	{
		GtkUIControl* nativeControl = nullptr;
		Device::EPropID propID = (Device::EPropID)id++;

		switch(uiControl->mType)
		{
		case EControlType::Button:
			nativeControl = new GtkUIButton(globals, row, col, deviceID, mUIState.GetButton(propID));
			break;

		case EControlType::Slider:
			if (gutterMode) // TODO: shouldn't be necessary any more, but pi seems to overflow the window without it #nullslider
				continue;

			nativeControl = new GtkUISlider(globals, row, col, deviceID, mUIState.GetSlider(propID));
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

void UIDevice::Static_PostCreate()
{
	for(UIDevice* uiDevice : gUIDevices)
		uiDevice->PostCreate();
}

void UIDevice::PostCreate()
{
	// no point updating the state, just re-apply it
	WriteStateToUI(mUIState);
}

//
// (abstract) UIState <-> GTK: called internally in several places
//

GtkUIControl* UIDevice::FindControlWithID(int id)
{
	for(GtkUIControl* control : mNativeControls)
		if (control->GetID() == id)
			return control;

	return nullptr;
}

void UIDevice::ReadStateFromUI(UIState& uiState)
{
    UIButton& uiButton = uiState.GetButton(Device::EPropID::Enabled);
    UISlider& uiSlider = uiState.GetSlider(Device::EPropID::Value);

	// if we create all controls (see #nullslider) then we can use each mID as an index into mControls[]
	if (GtkUIControl* button = FindControlWithID(uiButton.mID))
		button->Read(uiButton);
	if (GtkUIControl* slider = FindControlWithID(uiSlider.mID))
		slider->Read(uiSlider);
}

void UIDevice::WriteStateToUI(const UIState& uiState, bool isRefresh)
{
	if (Refresh_SetChangedAndCheckCanApply(isRefresh))
	{
		gInCallback = true;

		const UIButton& uiButton = uiState.GetButton(Device::EPropID::Enabled);
		const UISlider& uiSlider = uiState.GetSlider(Device::EPropID::Value);

		if (GtkUIControl* button = FindControlWithID(uiButton.mID))
			button->Write(uiButton);
		if (GtkUIControl* slider = FindControlWithID(uiSlider.mID))
			slider->Write(uiSlider);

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
	for(GtkUIControl* control : mNativeControls)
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
		UIButton& uiButton = mUIState.GetButton(Device::EPropID::Enabled);
		UISlider& uiSlider = mUIState.GetSlider(Device::EPropID::Value);

		uiButton.mLabel = mFriendlyName;
		ReadStateFromUI(mUIState);

		// pass UIState to Device to update its internal state and abstract UIState
		switch(event)
		{
		case DeviceMessage::Event::EnableClicked:
			message->mEventParam.b = uiButton.mPressed;
			device->EnabledClicked(mUIState, *message);
			break;

		case DeviceMessage::Event::ValueChanged:
			message->mEventParam.f = uiSlider.mValue;
			device->ValueChanged(mUIState, *message);
			break;
		}

		// write updated UIState back to Gtk
		WriteStateToUI(mUIState);

		// queue message, will ultimately call Source::Worker_HandleMessage()
		Worker::Static_QueueMessage(message);

		return true;
	}

	return false;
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

void UIDevice::RefreshUIFromDevice()
{
	// re-fetch the ui state from the device
	UIButton& uiButton = mUIState.GetButton(Device::EPropID::Enabled);
	uiButton.mLabel = mFriendlyName;
	mDevice->GetUIState(mUIState);

	// apply it to the gtk ui
	WriteStateToUI(mUIState, true);
}
