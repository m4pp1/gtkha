#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "Device/Refresh.h" // not ideal
#include "Device/BaseClasses/DeviceFactory.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"
#include "Message/MessageHandler.h"
#include "Message/MessageWorker.h"
#include "Loader/Main.h" // weird cycle?
#include "Loader/Layout/Node/UI/Control/LabelUILayoutNode.h"
#include "Loader/Layout/Node/UI/Control/ButtonUILayoutNode.h"
#include "Loader/Layout/Node/UI/Control/SliderUILayoutNode.h"
#include "Loader/Layout/Node/UI/Control/SelectUILayoutNode.h"
#include "Loader/Layout/Node/UI/Control/ImageUILayoutNode.h"
#include "Util/ParseText.h"
#include <unistd.h>

//
//
//

static UIMain* gUIMain;
static bool gInCallback; // equivalent of same flag in LiveDevice to prevent reentrancy when we update ui

//
// TODO: move all these functions after the derived class implementations or move those implementations out
//

void UILayoutNode::Static_SetUIMain(UIMain* uiMain)
{
	gUIMain = uiMain;
}

// from Device* Reader::CreateDeviceFromHNode(const HNode& deviceNode)
bool UILayoutNode::Load(const HNode* hNode, const InitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	mUpdateFrequency = RefreshHandler::DefaultUpdateFrequency;
	if (const char* value = hNode->GetValue("frequency"))
		mUpdateFrequency = atof(value);

	bool error = false;
	const char* label = nullptr;
	const Reflectable::Data& reflectionData = GetReflectionData(); // cache this? [per Device::RefreshFrom()]
	for(const PropertyDef& def : reflectionData.mDefs)
	{
		const char* defName = def.mName;
		const int flags = def.mFlags;
		
		if (flags & PropertyDef::Flag_ConfigIgnore)
			;
		else if (const char* text = hNode->GetValue(defName))
		{
			switch(def.mType)
			{
			case PropertyType::Bool:
				if (BoolPropertyData* typedData = GetPropDataFor<BoolPropertyData>(def))
					typedData->Set(!strcmp(text,"true") || atoi(text)==1);
				break;
			case PropertyType::Int:
				if (IntPropertyData* typedData = GetPropDataFor<IntPropertyData>(def))
					typedData->Set(atoi(text));
				break;
			case PropertyType::Float:
				if (FloatPropertyData* typedData = GetPropDataFor<FloatPropertyData>(def))
					typedData->Set(atof(text));
				break;
			case PropertyType::FixedString:
				if (FixedStringPropertyData* typedData = GetPropDataFor<FixedStringPropertyData>(def))
				{
					label = text;
					if (flags & PropertyDef::Flag_ConfigParseText)
						typedData->Set(ParseText(text));
					else
						typedData->Set(text);
				}
				break;
			default:
				printf("unhandled type: %d\n", (int)def.mType); // eg. definitely don't know how to parse enums
				break;
			}
		}
		else if (flags & PropertyDef::Flag_ConfigMandatory)
		{
			printf("%s: missing param from section=%s (label=%s)\n", defName, hNode->GetID(), label); // TODO: config file name
			error = true;
		}
	}
	assert(!error);
	return (error == false);
}

void UILayoutNode::RegisterForRefresh(RefreshHandler& refresh)
{
	if (mIsDynamic)
		refresh.AddUINode(this, mUpdateFrequency);

	mWorker = refresh.GetWorker(mUpdateFrequency);
}

void UILayoutNode::PostAttach()
{
	gUIMain->PostAttach(mControls);
}

void UILayoutNode::Static_PostRefresh(UILayoutNode* uiNode)
{
	uiNode->CopyPropertiesToUIControls();

	// CopyUIControlToNative() calls CopyUIControlToNative(), which definitely needs guarding.
	// i've chosen to guard the whole update, which is possibly excessive - callers could do this themselves
	std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);
	uiNode->CopyUIControlToNative();
}

void UILayoutNode::CopyUIControlToNative()
{
	gInCallback = true;
	gUIMain->CopyUIControlToNative(mControls);
	gInCallback = false;
}

UILayoutNode::~UILayoutNode()
{
	if (mIsDynamic)
		RefreshHandler::Static_RemoveUINode(this);
}

//
// generic button/slider ui node which reads data from a {Source,Device} pair
// intent is this replaces DeviceLayoutNode
//

class DeviceUILayoutNode : public UILayoutNode, Refreshable
{
public:
	// static
	static const char* Static_GetNodeName() { return "uidevice"; }

	// Reflectable
	virtual THash GetType() const override { return 'LDEV'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
	}

	// UILayoutNode
	DeviceUILayoutNode()
		: UILayoutNode()
	{
	}
	~DeviceUILayoutNode()
	{
		if (mDevice) RefreshHandler::Static_RemoveDevice(mDevice);
		RefreshHandler::Static_RemoveRefreshable(this);

		// delete Refreshable::mDevice, set in CreateRefreshableDevice()
		delete mDevice;
	}

	// this needs to run
	// - not inside the ctor, or Load() as both are run during test init and legit init
	// - so we have this crufty function
	virtual bool Load(const HNode* hNode, const InitData& init) override
	{
		if (!UILayoutNode::Load(hNode, init))
			return false;

		// - this will go through the registered 'Source's, find one matching our node (which is going to be a problem cuz it'll clash)
		//   and use it to create a Device which can be a target for updates during Refresh
		// - it can actually create a SourceDevice or ReaderDevice, but we're expecting a SourceDevice
		// - the SourceDevice we created will be registered via refresh.AddSourceDevice()
		// - when a refresh completes it calls LiveDevice::Static_RefreshCompleted() with the results
		//   which updates any 'LiveDevice's then deletes the Device
		//   so we need to get something in first to catch ours
		const char* sourceName = hNode->GetValue("source");
		bool ok = CreateRefreshableDevice(this, sourceName, hNode, init.mRefresh); // set (our) Refreshable.mDevice
		return ok;
	}

	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		mButton = uiFactory->CreateToggleButton();
		mButton->mEnabled = false;

		mSlider = uiFactory->CreateSlider();
		mSlider->mEnabled = false;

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
	virtual void Refreshed()
	{
		// copy data from Device to properties
		// contextually, this is a BasicDevice, though really we should have some kind of rtti cast to confirm this
		BasicDevice* basicDevice = (BasicDevice*)mDevice;

		// enable things
		mButton->mEnabled = basicDevice->mValid;
		mSlider->mEnabled = basicDevice->mValid;

		// note that the bulk of our already updated by our caller calling our mDevice->RefreshFrom()
		// and then that triggering bindings to update our ui

		// since we don't set mIsDynamic, which would get us a Worker_Refresh() call [that we don't need]
		// it also means we didn't call RefreshHandler::AddUINode(this) so we won't get a call to Static_PostRefresh(this)
		// which would call our UINode::CopyUIControlToNative()
		// so we need to trigger a ui -> gtk update ourselves, which we can do here, as we're on the main thread
		CopyUIControlToNative(); // TODO: should use Static_PostRefresh() instead?
	}

	// we have options
	// - implement UIEvent(), forward the event to the DeviceFactory, 
	//   which means the message is processed on its own MessageQueue (sounds safest, also has a public accessor)
	// - implement Worker_Message and relay the message that way,
	//   but this will be executed on the UINodes queue
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override
	{
		// build a new DeviceMessage to pass to factory
		DeviceFactory* source = mDevice->mOwner;
		DeviceMessage* deviceMessage = new DeviceMessage(source); // remember to new, handler will delete
		deviceMessage->mDevice = mDevice;

		// remap from UIControl property to a Device property, per BasicDeviceUI::UIControlStateChangedUpdateDevice()
		BasicDevice* basicDevice = (BasicDevice*)mDevice;
		if (outMessage.mChangedProperty == &mButton->mPressed)
		{
			#ifdef USE_BINDING_BIDIRECTIONAL
			#else
			basicDevice->mEnabled = mButton->mPressed;
			#endif
			deviceMessage->mChangedProperty = &basicDevice->mEnabled;
		}
		else if (outMessage.mChangedProperty == &mSlider->mValue)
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
		assert(deviceMessage->mChangedProperty); // possibly we later support ModifyDeviceMessage() nulling this and skipping?
		source->QueueWorkerMessage(deviceMessage);

		// clear mChangedProperty, so caller won't attempt to relay message to our own handler
		outMessage.mChangedProperty = nullptr;
	}

	void ModifyDeviceMessage(DeviceMessage& message)
	{
		mDevice->mOwner->UI_ChangedDeviceProperty(*mDevice, message);
		//printf("device:%d button:%d\n", nestDevice->mEnabled.Get(), mButton->mPressed.Get());
	}

	// properties (none: we use ones from Device)

	// controls
	UIToggleButton* mButton;
	UISlider*       mSlider;
};

//
// UI Events
//

// DeviceFactory implementations manage a custom owner, our needs are fairly simple so just use a single one
class UINodeMessageHandler : public MessageHandler
{
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> sharedMessage, MessageWorkerData* workerData, float& outRequeueDelay)
	{
		Message* message = sharedMessage.get();
		UINodeMessage* nodeMessage = reinterpret_cast<UINodeMessage*>(message);
		assert(nodeMessage);
	
		UILayoutNode* node = nodeMessage->mNode;
		node->Worker_Message(*nodeMessage);
		assert(node->mLockCount);
		node->mLockCount--;

		return true; // TODO: see MessageHandler::Worker_HandleMessage() comment
	}
	virtual std::string Worker_Describe() const
	{
		// TODO: probably something like DeviceMessage::Describe()
		return "generic UINodeMessageHandler";
	}
} gUINodeMessageHandler;

void UILayoutNode::Static_Control_Callback(void* param, UIControl* control)
{
	// LiveDevice::Static_DeviceCommon(void* param, UIControl* control)
	if (gInCallback)
		return;

	UILayoutNode* uiNode = (UILayoutNode*)param;

	// void LiveDevice::ProcessEvent(UIControl* control)
	UINodeMessage* message = new UINodeMessage(&gUINodeMessageHandler);

	// read Gtk state into abstract UIState
	{
		std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);
		gUIMain->CopyNativeToUIControl(uiNode->mControls);
	}
	bool fudge = uiNode->CopyUIControlsToProperties(); // we could roll this into UIEvent, per DeviceUI::UIControlStateChangedUpdateDevice

	// set a default and check it wasn't null
	message->mNode = uiNode;
	message->mChangedProperty = control->GetEventProperty();
	assert(message->mChangedProperty != nullptr || fudge);

	// call event handler, which can adjust message however it likes, or null mChangedProperty
	uiNode->UIEvent(control, *message);

	uiNode->CopyUIControlToNative();

	if (message->mChangedProperty || fudge)
	{
		MessageWorker* worker = uiNode->mWorker;
		assert(worker);

		worker->QueueMessage(message);

		uiNode->mLockCount++;
	}
	else
	{
		// message was not queued, delete it
		delete message;
	}
}

//
// Controls
//

UIControl* UILayoutNode::CreateRootControl(UIMain* uiMain)
{
	UIFactory* uiFactory = uiMain->GetFactory();
	UIControl* box = uiFactory->CreateBoxContainer(EOrientation::Horizontal);

	// - i haven't attempted to do any of the things our CreateControls() does 
	//   to the root, as afaics they are redundant
	// - consequently, nothing has set a ControlCreatedHandler yet, so
	//   - our caller will have to add the returned UIControl to mControls[]
	//   - we don't need to call SetControlCreatedHandler(null) here
	return box;
}

bool UILayoutNode::CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls)
{
	UIFactory::CallbackData callbackData;
	callbackData.mCallbackFunction = Static_Control_Callback;
	callbackData.mCallbackParam = this;
	UIFactory* uiFactory = uiMain->GetFactory();
	uiFactory->PushCallbackData(callbackData);

	// helper so UIControls created during InternalCreateControls() get auto-added to mControls[]
	// particularly helpful for DeviceUI classes, which create a lot
	{
		uiFactory->SetControlCreatedHandler(this);

		InternalCreateControls(uiFactory);

		uiFactory->SetControlCreatedHandler(nullptr);
	}

	// remaining code was moved from UINodeLayoutNode::CreateControls():

#if 0	
	for(UIControl* control : mControls)
		outControls.push_back(control);
#else
	// add the controls we just created (ie. not the root) to outControls
	// we'll also AddChild() them, so they're ready to be parented to the UIFrame in the ApplyLayout() call
	UIBoxContainer::Setup setup;
	for(UIControl* control : mControls)
		if (control != mControls[0])
		{
			outControls.push_back(control);
			setup.AddChild(control);
		}
#endif

	// hacky update call, should be <somewhere else>
	// - UINode properties -> UIControl properties
#if 0	
	CopyUIControlToNative();
#else // afaics this is what LiveDevice did and this confusion would explain why we appeared to call the function twice
	CopyPropertiesToUIControls();
#endif
	// - ?
	uiMain->ApplyLayout(mControls);

	// new-style layout apply
	UIBoxContainer* root = (UIBoxContainer*)mControls[0];
	uiFactory->ContainerApply(*root, setup);

	// - UIControl properties -> GTK
	CopyUIControlToNative(); // (yes, it's odd this is called twice, but we do need some copy here)

	uiFactory->PopCallbackData();

	return true;
}

//
// Node creation
//
// goals
// - i don't want two sets of code, one checking types and another with the same checks
//   but also creating the appropriate type.
//   downside is that we need the 'bTest' logic per line
// - another option was just to 'new' the correct type, but leave it uninitialised.
//   this is also shorter, but has the downside that we wouldn't be consistently using CreateChild(),
//   as all other types are
// - for those reasons, the 'per-class' logic per line is clunky, but still preferable imo
// - since we call CreateChild<T>, it will call Load() on the class, which may fail.
//   in that case, everything will be cleaned up and we will return null -
//   but, critially, no other factory functions have to be aware of a class which we are responsible for
//   hence the seapration between SupportsName() and Create()
// - TODO: ideally these create methods would come last method in this cpp
//

bool UILayoutNode::Static_SupportsName(const HNode* hNode)
{
	UILayoutNode* dummy = nullptr;

	bool supported = Static_PrivateCreate(hNode, nullptr, nullptr, true, &dummy);
	assertm(!dummy, "Static_PrivateCreate() with bTest should not return an object");

	return supported;
}

UILayoutNode* UILayoutNode::Static_Create(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init)
{
	UILayoutNode* ret = nullptr;

	if (Static_PrivateCreate(hNode, parentLayoutNode, &init, false, &ret))
		return ret;

	return nullptr;
}

bool UILayoutNode::Static_PrivateCreate(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData* init, bool bTest, UILayoutNode** outChildNode)
{
	UILayoutNode* ret = nullptr;
	bool bRecognised = true;

	// if nothing else, we can macro this
	if (hNode->mName == LabelUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<LabelUILayoutNode>(hNode, *init);
	else if (hNode->mName == ButtonUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<ButtonUILayoutNode>(hNode, *init);
	else if (hNode->mName == ToggleButtonUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<ToggleButtonUILayoutNode>(hNode, *init);
	else if (hNode->mName == SliderUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<SliderUILayoutNode>(hNode, *init);
	else if (hNode->mName == SelectUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<SelectUILayoutNode>(hNode, *init);
	else if (hNode->mName == ImageUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<ImageUILayoutNode>(hNode, *init);
	/*else if (hNode->mName == NestDeviceUINode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<NestDeviceUINode>(hNode, *init);*/
	else if (hNode->mName == DeviceUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<DeviceUILayoutNode>(hNode, *init);
	else
		bRecognised = false;

	if (bTest)
		return bRecognised;
	else if (ret)
	{
		// any remaining construction goes here
		ret->RegisterForRefresh(init->mRefresh);

		*outChildNode = ret;
		return true;
	}

	return false;
}
