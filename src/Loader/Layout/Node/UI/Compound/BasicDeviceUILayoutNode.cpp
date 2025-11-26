#include "Loader/Layout/Node/UI/Compound/BasicDeviceUILayoutNode.h"
#include "Device/BaseClasses/DeviceFactory.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"
#include "Device/Refresh.h"
#include "Loader/Main.h"

BasicDeviceUILayoutNode::BasicDeviceUILayoutNode()
	: UILayoutNode()
{
}

BasicDeviceUILayoutNode::~BasicDeviceUILayoutNode()
{
	RefreshHandler::Static_RemoveRefreshable(this);

	// delete Refreshable::mDevice, set in CreateRefreshableDevice()
	delete mDevice;
}

// this needs to run
// - not inside the ctor, or Load() as both are run during test init and legit init
// - so we have this crufty function
bool BasicDeviceUILayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!UILayoutNode::Load(hNode, init))
		return false;

	// - this will go through the registered 'Source's, find one matching our node (which is going to be a problem cuz it'll clash)
	//   and use it to create a Device which can be a target for updates during Refresh
	// - it can actually create a SourceDevice or ReaderDevice, but we're expecting a SourceDevice
	// - the SourceDevice we created will be registered via refresh.AddSourceDevice()
	// - when a refresh completes it calls DeviceLayoutNode::Static_RefreshCompleted() with the results
	//   which updates any 'DeviceLayoutNode's then deletes the Device
	//   so we need to get something in first to catch ours
	const char* sourceName;
	if (hNode->mName == Static_GetNodeName())
		sourceName = hNode->GetValue("source"); // we were created via name "uidevice"
	else
		sourceName = hNode->mName.c_str(); // we were created via IsSourceName()
	mDevice = CreateRefreshableDevice(this, sourceName, hNode, init.mRefresh);
	return (mDevice != nullptr);
}

void BasicDeviceUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mButton = uiFactory->CreateToggleButton();
	mButton->mEnabled = false;

	mSlider = uiFactory->CreateSlider();
	mSlider->mEnabled = false;
	mSlider->mParentFill = true;

	DeviceFactory* factory = mDevice->mOwner;
	float sliderMin, sliderMax, sliderStep;
	if (factory->UI_GetSliderRanges(sliderMin, sliderMax, sliderStep))
	{
		mSlider->mMin.Set(sliderMin);
		mSlider->mMax.Set(sliderMax);
		mSlider->mStep.Set(sliderStep);
	}

	// we bind our properties to the control data, but tbh possibly we could bind directly from the Refreshable::mDevice
	#ifdef USE_BINDING
	BasicDevice* basicDevice = (BasicDevice*)mDevice;
	PropertyBinding::Bind(basicDevice, &basicDevice->mName,    mButton, &mButton->mLabel,   false);
	PropertyBinding::Bind(basicDevice, &basicDevice->mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
	PropertyBinding::Bind(basicDevice, &basicDevice->mValue,   mSlider, &mSlider->mValue,   USE_BINDING_BIDIRECTIONAL);
	if (PropertyData* suffixProperty = factory->UI_GetLabelSuffixPropertyFor(*mDevice))
		PropertyBinding::Bind(mDevice, suffixProperty, mButton, &mButton->mLabelSuffix, false);
	#endif
}

// afaics we don't need a Worker_Refresh() or to set mIsDynamic
// we'll instead rely on getting our Refreshable callback called

// Refreshable
void BasicDeviceUILayoutNode::RefreshComplete(Device* sourceDevice, bool applyResults)
{
	// we call CanApplyResults() though it's pointless as we don't use the UILayoutNode queue to send messages (they are translated to DeviceMessage)
	if (applyResults && CanApplyResults())
	{
		mDevice->RefreshFrom(*sourceDevice);
		Refreshed();
	}

	UILayoutNode::RefreshComplete(sourceDevice, applyResults);
}

void BasicDeviceUILayoutNode::Refreshed()
{
	UILayoutNode::Worker_Refresh();

	// copy data from Device to properties
	// contextually, this is a BasicDevice, though really we should have some kind of rtti cast to confirm this
	BasicDevice* basicDevice = (BasicDevice*)mDevice;

	// enable things
	mButton->mEnabled = basicDevice->mValid;
	mSlider->mEnabled = basicDevice->mValid;

	// TODO: set slider visibility, both of these
	// - HueDeviceUI::CopyDeviceStateToUIControls()
	// - ScriptDeviceUI::CopyDeviceStateToUIControls()
	// have custom functionality to set mSlider->mVisible
	// however as this class entirely replaces DeviceUI classes, we lose that functionality
	// this need reimplementing some other way
	// eg. somehow move HueDevice::mHasBrightness and ScriptDevice::mHasValue up to BasicDevice

	// note that the bulk of our already updated by our caller calling our mDevice->RefreshFrom()
	// and then that triggering bindings to update our ui

#if 0 // when our caller calls its baseclass function it will do this anyway
	// since we don't set mIsDynamic, which would get us a Worker_Refresh() call [that we don't need]
	// it also means we didn't call RefreshHandler::AddUINode(this) so we won't get a call to Static_PostRefresh(this)
	// which would call our UINode::CopyUIControlToNative()
	// so we need to trigger a ui -> gtk update ourselves, which we can do here, as we're on the main thread
	CopyUIControlToNative(); // TODO: should use Static_PostRefresh() instead?
#endif	
}

// we have options
// - implement UIEvent(), forward the event to the DeviceFactory, 
//   which means the message is processed on its own MessageQueue (sounds safest, also has a public accessor)
// - implement Worker_Message and relay the message that way,
//   but this will be executed on the UINodes queue
void BasicDeviceUILayoutNode::UIEvent(UIControl* control, UINodeMessage& outMessage)
{
	// build a new DeviceMessage to pass to factory
	DeviceFactory* source = mDevice->mOwner;
	DeviceMessage* deviceMessage = new DeviceMessage(source); // remember to new, handler will delete
	deviceMessage->mDevice = mDevice;

	// remap from UIControl property to a Device property, per BasicDeviceUI::UIControlStateChangedUpdateDevice()
	BasicDevice* basicDevice = (BasicDevice*)mDevice;
	if (outMessage.mChangedControl == mButton)
	{
		#ifdef USE_BINDING_BIDIRECTIONAL
		#else
		basicDevice->mEnabled = mButton->mPressed;
		#endif
		deviceMessage->mChangedProperty = &basicDevice->mEnabled;
	}
	else if (outMessage.mChangedControl == mSlider)
	{
		#ifdef USE_BINDING_BIDIRECTIONAL
		#else
		basicDevice->mValue = mSlider->mValue;
		#endif
		deviceMessage->mChangedProperty = &basicDevice->mValue;
	}
	else
		assert(false);
	ModifyDeviceMessage(*deviceMessage);
	assert(deviceMessage->mChangedProperty);
	if (deviceMessage->mChangedProperty != DeviceMessage::PropNone)
		source->QueueWorkerMessage(deviceMessage);
	else
		delete deviceMessage;

	// clear mChangedProperty, so caller won't attempt to relay message to our own handler
	outMessage.mChangedControl = nullptr;
}

void BasicDeviceUILayoutNode::ModifyDeviceMessage(DeviceMessage& message)
{
	mDevice->mOwner->UI_ChangedDeviceProperty(*mDevice, message);
	//printf("device:%d button:%d\n", nestDevice->mEnabled.Get(), mButton->mPressed.Get());
}
