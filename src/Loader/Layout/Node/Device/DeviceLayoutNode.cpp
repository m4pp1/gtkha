#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Loader/Main.h"
#include "Device/BaseClasses/Device.h"
#include "Device/BaseClasses/DeviceUI.h"
#include "Device/Derived/Sources/Source.h" // probably only need factory, parent class
#include "Device/DeviceMessage.h"
#include "Device/Refresh.h"

int DeviceLayoutNode::gBadID = 0;
std::vector<DeviceLayoutNode*> DeviceLayoutNode::gAll;

bool DeviceLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

#if 1
	const std::string& factoryName = hNode->mName;
	bool ok = CreateRefreshableDevice(this, factoryName, hNode, init.mRefresh);
	if (!ok)
		return false;

	Device* device = mDevice;
#else
	float updateFrequency;
	Device* device = CreateDevice(hNode, init.mRefresh, updateFrequency);
	if (!device)
		return false;
#endif		

	std::string path = hNode->GetFullPath() + "=" + device->mIniID;

	mDevice = device;

	int badID = gBadID++;
	printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
	device->mIDInt = badID;

	gAll.push_back(this);
#if 0	
	init.mRefresh.AddDeviceRefreshable(this, (Source*)mDevice->mOwner, updateFrequency);
#endif

	return true;
}

DeviceLayoutNode::~DeviceLayoutNode()
{
	RefreshHandler::Static_RemoveRefreshable(this);
#if 0
	RefreshHandler::Static_RemoveDevice(mDevice);
#endif	

	std::vector<DeviceLayoutNode*>::iterator iter = std::find(gAll.begin(), gAll.end(), this);
	if (iter != gAll.end())
		gAll.erase(iter);

	delete mDeviceUI;
	delete mDevice;
}

void DeviceLayoutNode::Static_CleanUp()
{
	assert(gAll.size() == 0);
}

// cloned from same UILayoutNode method. see there as we inherit all its issues
UIControl* DeviceLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateBoxContainer(EOrientation::Horizontal);
}

// weird helper: intention is this makes porting LiveDevice simpler
// - just the LiveDevice code comes here
// - we can then leave [caller] CreateControls() as LayoutNode stuff
void DeviceLayoutNode::CreateUI(std::vector<UIControl*>& outControls, bool& outShouldFillParent)
{
	UIFactory::CallbackData callbackData;
	callbackData.mCallbackFunction = Static_DeviceCommon;
	callbackData.mCallbackParam = this;
	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->PushCallbackData(callbackData);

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

	uiFactory->PopCallbackData();
}

bool DeviceLayoutNode::CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls)
{
	bool shouldFillParent;
	CreateUI(outControls, shouldFillParent);
	mPackingForParent.mFill = shouldFillParent;

	// since we're not a container type (we don't implement Container_CreateSetup()), 
	// it actually doesn't matter what we return (via outControls[]) here anyway

	// but we do still need to make sure that
	// - outControls[] are all added as children of the root
	UIBoxContainer::Setup setup;
	for(UIControl* control : outControls)
		if (uiMain->ControlNeedsContainerAdd(control))
		{
			const bool fill = control->mParentFill;
			setup.AddChild(control, fill, fill);
		}
	// - we call ApplyLayout() on the root
	std::vector<UIControl*> rootControls;
	assert(mControls.size() == 1); // since DeviceUI maintains its own controls array, this should just contain the root control
	rootControls.push_back(mControls[0]);
	uiMain->ApplyLayout(rootControls);

	// apply container packing
	UIBoxContainer* boxContainer = (UIBoxContainer*)mControls[0];
	uiMain->GetFactory()->ContainerApply(*boxContainer, setup);

	return true;
}

// Admittedly is largely in this file because it has a UIMain
void DeviceLayoutNode::PostAttach()
{
	gUIMain->PostAttach(mDeviceUI->mControls);
}

void DeviceLayoutNode::CopyNativeToUIControl()
{
	gUIMain->CopyNativeToUIControl(mDeviceUI->mControls);
}

void DeviceLayoutNode::CopyUIControlToNative(bool isRefresh)
{
	if (Refresh_SetChangedAndCheckCanApply(isRefresh))
	{
		gUIMain->CopyUIControlToNative(mDeviceUI->mControls);
	}
}

//
// Relay events from Gtk to a DeviceLayoutNode
//
// - when our Gtk types call g_signal_connect() they pass their 'this' pointer, but we don't need it here
// - this is a fairly awful brute force search, hopefully we could improve on that (e.g. at least pass the DeviceLayoutNode)
//

void DeviceLayoutNode::Static_DeviceCommon(void* param, UIControl* control)
{
	DeviceLayoutNode* node = (DeviceLayoutNode*)param;
	assert(node);

	// sanity check that it's one of our controls
	const std::vector<UIControl*>& controls = node->mDeviceUI->mControls;
	assert(std::find(controls.begin(), controls.end(), control) != controls.end());

	node->ProcessEvent(control);
}

void DeviceLayoutNode::ProcessEvent(UIControl* control)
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
	else
	{
		delete message;
	}
}

//
// fiddly refresh logic
//

void DeviceLayoutNode::RefreshStarted()
{
	// previously we had a NeedsRefresh() filter here, 
	// but since we have are now called from a list which we were explicitly added to, that has become unnecessary

	mRefreshing = true;
}

bool DeviceLayoutNode::Refresh_SetChangedAndCheckCanApply(bool isRefresh)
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

// note: since we're called from the main thread, we won't conflict with SyncUpdate
void DeviceLayoutNode::RefreshComplete(const std::vector<Device*>& results, bool applyResults)
{
	if (applyResults)
		for(Device* result : results)
			if (mDevice->mIniID == result->mIniID)
			{
				// update the devices state from the new state
				mDevice->RefreshFrom(*result);

				// update the ui from the updated device
				RefreshUIFromDevice();
			}

	mRefreshing = false;
}

void DeviceLayoutNode::RefreshUIFromDevice()
{
	// disable all controls for DeviceLayoutNodes which have not yet been set Valid (by receiving state from a Populate, during refresh)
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

void DeviceLayoutNode::Static_SyncUpdate()
{
	for(DeviceLayoutNode* node : gAll)
		if (node->mDevice->mOwner->NeedsSyncUpdate())
			if (node->mDevice->mValid) // don't update until controls have been created
				node->RefreshUIFromDevice();
}
