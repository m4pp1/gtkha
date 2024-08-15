#include "LiveDevice.h"
#include "Device/Sources/Source.h"
#include "Device/DeviceMessage.h"
#include "Device/DeviceUI.h"
#include "Device/Page.h"
#include "Message/MessageWorker.h"
#include "UI/UIMain.h"

//
//
//

std::vector<LiveDevice*> LiveDevice::gLiveDevices;
UIMain* LiveDevice::gUIMain;

bool LiveDevice::gInCallback;

//
// Creation
//

void LiveDevice::Static_Init(UIMain* uiMain)
{
	gUIMain = uiMain;
}

void LiveDevice::Static_AddUninitDevice(Device* device, const std::string& label, const Page* page)
{
	gLiveDevices.push_back(new LiveDevice(device, label, page));
}

LiveDevice::LiveDevice(Device* device, const std::string& friendlyName, const Page* page)
	: mDevice(device)
	, mFriendlyName(friendlyName)
	, mPage(page)
	, mDeviceUI(device->mOwner->CreateDeviceUI(device))
	, mUIState()
	, mSyncUpdate(device->mOwner->NeedsSyncUpdate())
{
}

//
// Cleanup
//

void LiveDevice::Static_CleanUp()
{
	for(LiveDevice* device : gLiveDevices)
		delete device;
	gLiveDevices.clear();
}

LiveDevice::~LiveDevice()
{
	delete mDeviceUI;
	delete mDevice;
}

//
// Expose devices for page creation
//

void LiveDevice::Static_GetDevicesForPage(const Page* page, std::vector<LiveDevice*>& outDevices)
{
	for(LiveDevice* liveDevice : gLiveDevices)
		if (liveDevice->mPage == page)
			outDevices.push_back(liveDevice);
}

//
// Control setup
//

void LiveDevice::CreateUI(UIFactory::State* globals, bool& useExpandPackingInParent)
{
	assert(mDevice);

	// hack: globals setup
	globals->mCallbackFunction = Static_DeviceCommon;
	globals->mCallbackParam = this;
	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->SetState(globals);

	// Create controls
	mDeviceUI->CreateUIControls(uiFactory, mUIState);

	// Get initial UIState

	// init defaults should be redundant; currently UIControl derived types init their members
	// but tbh
	// - nothing in UIState should *read* the UIState
	// - everything in UIState should be initialized by the call (we could confirm this)
	// query _some_ state (we're mainly interested in mValueSliderVisible)
	mDeviceUI->GetUIState(mUIState);

	// clear bulk of state, since !mDevice->mValid
	// this hopefully means we can avoid several mValid checks in GetUIState() implementations
	for(UIControl* control : mUIState.mControls)
	{
		control->mEnabled = false;

		switch(control->mType)
		{
		case EControlType::Label:
			control->mEnabled = true; // doesn't seem any point disabling these
			break;
		case EControlType::ToggleButton:
			UIState::ToToggleButton(*control).mPressed.SetBool(false);
			break;
		case EControlType::Slider:
			UIState::ToSlider(*control).mValue.SetFloat(0);
			break;
		}
	}

	// Apply layout, now all controls have been created
	gUIMain->ApplyLayout(mUIState.mControls);

	// Write UIState to native controls
	WriteStateToUI(mUIState);

	// Set output data
	useExpandPackingInParent = mUIState.mUseExpandPackingInParent;

	// mark inited
	mHadCreateUI = true;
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
	assertm(mHadCreateUI, "%s: LiveDevice has not had CreateUI(), eg. no PageCreate_() call for page %s\n",
		mFriendlyName.c_str(), 
		mPage->mName.c_str());

	// no point updating the state, just re-apply it
	WriteStateToUI(mUIState);
}

//
// (abstract) UIState <-> GTK: called internally in several places
//

void LiveDevice::ReadStateFromUI(UIState& uiState)
{
	gUIMain->ReadStateFromNative(uiState.mControls);
}

void LiveDevice::WriteStateToUI(const UIState& uiState, bool isRefresh)
{
	if (Refresh_SetChangedAndCheckCanApply(isRefresh))
	{
		gInCallback = true;

		gUIMain->WriteStateToNative(uiState.mControls);

		gInCallback = false;
	}
}

//
// Relay events from Gtk to a LiveDevice
//
// - when our Gtk types call g_signal_connect() they pass their 'this' pointer, but we don't need it here
// - this is a fairly awful brute force search, hopefully we could improve on that (e.g. at least pass the LiveDevice)
//

void LiveDevice::Static_DeviceCommon(void* param, UIControl* control)
{
	if (gInCallback)
		return;

	LiveDevice* liveDevice = (LiveDevice*)param;
	assert(liveDevice);

	for(int index = 0; index < liveDevice->mUIState.mControls.size(); ++index)
	{
		UIControl* deviceControl = liveDevice->mUIState.mControls[index];

		if (deviceControl == control)
		{
			liveDevice->ProcessEvent(index);
			return;
		}
	}

	assert(false); // failed to find a device to process event
}

void LiveDevice::ProcessEvent(int ctrlID)
{
	MessageHandler* handler = mDevice->mOwner;

	// prepare generic message
	DeviceMessage* message = new DeviceMessage;
	message->mHandler = handler;
	message->mDevice = mDevice;
	message->mChangedPropID = DeviceMessage::PropID_Unset;

	// read Gtk state into abstract UIState
	ReadStateFromUI(mUIState);

	// notify Device of UIState change, so it can
	// - read modified state
	// - update any other elements as needed
	// - update associatied properties
	// - if required, change DeviceMessage
	mDeviceUI->UIStateChanged(ctrlID, mUIState, *message);

	// UIStateChanged() implementations are responsible for mapping its ControlIDs to PropertyIDs.
	// 'Control's are a DeviceUI concept, handlers should only have to deal with 'Property's
	assert(message->mChangedPropID != DeviceMessage::PropID_Unset);

	// write updated UIState back to Gtk
	WriteStateToUI(mUIState);

	// queue message, will ultimately call Source::Worker_HandleMessage()
	if (message->mChangedPropID != DeviceMessage::PropID_None)
	{
		DeviceFactory* deviceOwner = mDevice->mOwner;
		MessageWorker* worker = deviceOwner->mWorker;

		assert(worker);
		worker->QueueMessage(message);
	}
}

//
// fiddly refresh logic
//

bool LiveDevice::NeedsRefresh(std::vector<Device*>& refreshDevices) const
{
	return std::find(refreshDevices.begin(), refreshDevices.end(), mDevice) != refreshDevices.end();
}

void LiveDevice::Static_RefreshStarted(std::vector<Device*>& refreshDevices)
{
	for(LiveDevice* liveDevice : gLiveDevices)
		if (liveDevice->NeedsRefresh(refreshDevices))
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

void LiveDevice::Static_RefreshCompleted(std::vector<Device*>& refreshDevices, std::vector<Device*> newDevices, bool isValid)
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

				// note: since we're called from the main thread, we won't conflict with SyncUpdate

				// sanity check that this device is in the list of devices we're trying to refresh
				if (liveDeviceToUpdate->NeedsRefresh(refreshDevices) == false)
					continue;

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
		if (liveDevice->NeedsRefresh(refreshDevices))
			liveDevice->mRefreshing = false;
}

void LiveDevice::RefreshUIFromDevice()
{
	// removes some logic from GetUIState()
	for(UIControl* control : mUIState.mControls)
		control->mEnabled = mDevice->mValid;

	// re-fetch the ui state from the device
	mDeviceUI->GetUIState(mUIState);

	// apply it to the gtk ui
	WriteStateToUI(mUIState, true);
}

//
//
//

void LiveDevice::Static_SyncUpdate()
{
	for(LiveDevice* liveDevice : gLiveDevices)
		if (liveDevice->mSyncUpdate)
			if (liveDevice->mDevice->mValid) // don't update until controls have been created
				liveDevice->RefreshUIFromDevice();
}
