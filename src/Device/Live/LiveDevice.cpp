#include "Device/Live/LiveDevice.h"
#include "Device/Live/Page.h"
#include "Device/Derived/Sources/Source.h"
#include "Device/BaseClasses/DeviceUI.h"
#include "Device/DeviceMessage.h"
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

LiveDevice* LiveDevice::Static_AddUninitDevice(Device* device, const std::string& label, const Page* page, const int column)
{
	LiveDevice* liveDevice = new LiveDevice(device, label, page, column);
	gLiveDevices.push_back(liveDevice);
	return liveDevice;
}

LiveDevice::LiveDevice(Device* device, const std::string& friendlyName, const Page* page, const int column)
	: mDevice(device)
	, mFriendlyName(friendlyName)
	, mPage(page)
	, mColumn(column)
	, mDeviceUI(nullptr)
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

/*void LiveDevice::Static_GetDevicesForPage(const Page* page, std::vector<LiveDevice*>& outDevices)
{
	for(LiveDevice* liveDevice : gLiveDevices)
		if (liveDevice->mPage == page)
			outDevices.push_back(liveDevice);
}*/

//
// Control setup
//

void LiveDevice::CreateUI(UIFactory::State* globals, std::vector<UIControl*>& outControls, bool& outShouldFillParent)
{
	assert(mDevice);

	// hack: globals setup
	globals->mCallbackFunction = Static_DeviceCommon;
	globals->mCallbackParam = this;
	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->SetState(globals);

	// Create controls
	assert(!mDeviceUI);
	mDeviceUI = mDevice->mOwner->CreateDeviceUI(mDevice, uiFactory);
	uiFactory->SetControlCreatedHandler(nullptr);

	// Get initial UIState

	// init defaults should be redundant; currently UIControl derived types init their members
	// but tbh
	// - nothing in UIState should *read* the UIState
	// - everything in UIState should be initialized by the call (we could confirm this)
	// query _some_ state (we're mainly interested in mValueSliderVisible)
	mDeviceUI->CopyDeviceStateToUIControls();

	std::vector<UIControl*> controls = mDeviceUI->mControls;

	// clear bulk of state, since !mDevice->mValid
	// this hopefully means we can avoid several mValid checks in GetUIState() implementations
	for(UIControl* control : controls)
	{
		control->mEnabled = false;

		switch(control->mType)
		{
		case EControlType::Label:
			control->mEnabled = true; // doesn't seem any point disabling these
			break;
		case EControlType::ToggleButton:
			UICast::ToToggleButton(*control).mPressed.Set(false);
			break;
		case EControlType::Slider:
			UICast::ToSlider(*control).mValue.Set(0.0f);
			break;
		}
	}

	// Apply layout, now all controls have been created
	gUIMain->ApplyLayout(controls);

	// Write UIState to native controls
	CopyUIControlToNative();

	// Set output data
	outControls = controls;
	outShouldFillParent = mDeviceUI->ShouldFillParent();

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
	CopyUIControlToNative();
}

//
// Admittedly is largely in this file because it has a UIMain
//

void LiveDevice::PostAttach()
{
	gUIMain->PostAttach(mDeviceUI->mControls);
}

//
// (abstract) UIState <-> GTK: called internally in several places
//

void LiveDevice::CopyNativeToUIControl()
{
	gUIMain->CopyNativeToUIControl(mDeviceUI->mControls);
}

void LiveDevice::CopyUIControlToNative(bool isRefresh)
{
	if (Refresh_SetChangedAndCheckCanApply(isRefresh))
	{
		gInCallback = true;

		gUIMain->CopyUIControlToNative(mDeviceUI->mControls);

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

	// sanity check that it's one of our controls
	const std::vector<UIControl*>& controls = liveDevice->mDeviceUI->mControls;
	assert(std::find(controls.begin(), controls.end(), control) != controls.end());

	liveDevice->ProcessEvent(control);
}

void LiveDevice::ProcessEvent(UIControl* control)
{
	MessageHandler* handler = mDevice->mOwner;

	// prepare generic message
	DeviceMessage* message = new DeviceMessage(handler);
	message->mDevice = mDevice;

	// read Gtk state into abstract UIState
	CopyNativeToUIControl();

	// notify Device of UIState change, so it can
	// - read modified state
	// - update any other elements as needed
	// - update associatied properties
	// - if required, change DeviceMessage
	mDeviceUI->UIControlStateChangedUpdateDevice(control, *message);

	// UIControlStateChangedUpdateDevice() implementations are responsible for mapping its ControlIDs to PropertyIDs.
	// 'Control's are a DeviceUI concept, handlers should only have to deal with 'Property's
	assert(message->mChangedProperty != nullptr);

	// write updated UIState back to Gtk
	CopyUIControlToNative();

	// queue message, will ultimately call Source::Worker_HandleMessage()
	if (message->mChangedProperty != DeviceMessage::PropNone)
	{
		DeviceFactory* deviceOwner = mDevice->mOwner;

		deviceOwner->QueueWorkerMessage(message);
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
	// disable all controls for LiveDevices which have not yet been set Valid (by receiving state from a Populate, during refresh)
	// - potentially this logic could move to CopyDeviceStateToUIControls(), if derived implementations call the base
	// - but TBH I'm not convinced the best general solution
	for(UIControl* control : mDeviceUI->mControls)
		control->mEnabled = mDevice->mValid;

	// re-fetch the ui state from the device
	mDeviceUI->CopyDeviceStateToUIControls();

	// apply it to the gtk ui
	CopyUIControlToNative(true);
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
