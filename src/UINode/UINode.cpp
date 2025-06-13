#include "UINode/UINode.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "Device/Refresh.h" // not ideal
#include "Device/BaseClasses/DeviceFactory.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"
#include "Device/Derived/Sources/Nest/Nest.h"
#include "Message/MessageHandler.h"
#include "Message/MessageWorker.h"
#include "Loader/Main.h" // weird cycle?
#include "Util/ParseText.h"
#include "Util/Exec.h"
#include <unistd.h>

//
//
//

static UIMain* gUIMain;
static bool gInCallback; // equivalent of same flag in LiveDevice to prevent reentrancy when we update ui

void UINode::Static_SetUIMain(UIMain* uiMain)
{
	gUIMain = uiMain;
}

UINode::UINode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
	, mUpdateFrequency(RefreshHandler::DefaultUpdateFrequency)
{
	if (const char* value = hNode->GetValue("frequency"))
		mUpdateFrequency = atof(value);
}

UINode::~UINode()
{
	for(UIControl* control : mControls)
		delete control;
}

// from Device* Reader::CreateDeviceFromHNode(const HNode& deviceNode)
void UINode::Load(const HNode& hNode)
{
	bool error = false;
	const char* label = nullptr;
	const Reflectable::Data& reflectionData = GetReflectionData(); // cache this? [per Device::RefreshFrom()]
	for(const PropertyDef& def : reflectionData.mDefs)
	{
		const char* defName = def.mName;
		const int flags = def.mFlags;
		
		if (flags & PropertyDef::Flag_ConfigIgnore)
			;
		else if (const char* text = hNode.GetValue(defName))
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
			printf("%s: missing param from section=%s (label=%s)\n", defName, hNode.GetID(), label); // TODO: config file name
			error = true;
		}
	}
	assert(!error); // potentially we could return an error here instead
}

void UINode::RegisterForRefresh(RefreshHandler& refresh)
{
	if (mIsDynamic)
		refresh.AddUINode(this, mUpdateFrequency);

	mWorker = refresh.GetWorker(mUpdateFrequency);
}

void UINode::_CreateControls(UIFactory* uiFactory)
{
	uiFactory->SetControlCreatedHandler(this);
}

void UINode::PostAttach()
{
	// moved from UINodeLayoutNode::PostAttach()
	gUIMain->PostAttach(mControls);
}

void UINode::Main_Update()
{
	gInCallback = true;
	gUIMain->CopyUIControlToNative(mControls);
	gInCallback = false;
}

//
//
//

struct LabelUINode : UINode
{
	// static
	static const char* Static_GetNodeName() { return "uilabel"; }

	// Reflectable
	virtual THash GetType() const override { return 'LLAB'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "text",   &mText,   PropertyDef::Flag_ConfigParseText);
		_Add(data, "getCmd", &mGetCmd, 0);
		// TODO: LabelDevice::mWidth logic
	}

	// UINode
	LabelUINode(const HNode* hNode, const InitData& init)
		: UINode(hNode, init)
	{
		if (strlen(mGetCmd.Get()))
			mIsDynamic = true;
	}

	virtual void _CreateControls(UIFactory* uiFactory) override
	{
		UINode::_CreateControls(uiFactory);

		mLabel = uiFactory->CreateLabel();
		mLabel->mSizeX.Set(100);

		#ifdef USE_BINDING
		PropertyBinding::Bind(
			this,   &mText, 
			mLabel, &mLabel->mLabel, 
			USE_BINDING_BIDIRECTIONAL);
		#endif		
	}

	virtual void Worker_Refresh() override
	{
		if (const char* cmd = mGetCmd.Get(); strlen(cmd))
		{
			Exec::TStringArray lines;
			int ret = Exec::Run(cmd, false, &lines);
			if (ret == 0)
				if (lines.size())
					mText.Set(ParseText(lines[0]).c_str());
		}
	}

	#ifdef USE_BINDING
	#else
	virtual void Main_Update() override
	{
		mLabel->mLabel.Set(mText.Get());

		UINode::Main_Update();
	}
	#endif

	// properties
	FixedStringPropertyData mText;
	FixedStringPropertyData mGetCmd;

	// controls
	UILabel* mLabel;
};

//
//
//

struct BaseButtonUINode : UINode
{
	// Reflectable
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "label",       &mText,        PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
	}

	// UINode
	BaseButtonUINode(const HNode* hNode, const InitData& init)
		: UINode(hNode, init)
	{
	}

	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override
	{
		printf("BaseButtonUINode::UIEvent\n");
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		printf("BaseButtonUINode::Worker_Message\n");
	}

	#ifdef USE_BINDING
	#else
	virtual void Main_Update() override
	{
		mButton->mLabel.Set(mText.Get());

		UINode::Main_Update();
	}
	#endif

	// properties
	FixedStringPropertyData mText;

	// controls
	UIButton* mButton;
};

//
//
//

struct ButtonUINode : BaseButtonUINode
{
	// static
	static const char* Static_GetNodeName() { return "uibutton"; }

	// Reflectable
	virtual THash GetType() const override { return 'LBUT'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BaseButtonUINode::Reflect(data);

		_Add(data, "clickCmd",    &mClickCmd,    PropertyDef::Flag_ConfigMandatory);
	}

	// UINode
	ButtonUINode(const HNode* hNode, const InitData& init)
		: BaseButtonUINode(hNode, init)
	{
	}

	virtual void _CreateControls(UIFactory* uiFactory) override
	{
		UINode::_CreateControls(uiFactory);

		mButton = uiFactory->CreateButton();

		#ifdef USE_BINDING
		PropertyBinding::Bind(this, &mText, mButton, &mButton->mLabel, false);
		#endif
	}

	// properties
	FixedStringPropertyData mClickCmd;
};

//
//
//

struct ToggleButtonUINode : BaseButtonUINode
{
	const bool TogglesNoisy = true;

	// static
	static const char* Static_GetNodeName() { return "uitogglebutton"; }

	// Reflectable
	virtual THash GetType() const override { return 'LTOG'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BaseButtonUINode::Reflect(data);

		_Add(data, "enabled",    &mEnabled,    PropertyDef::Flag_ConfigIgnore);
		_Add(data, "checkCmd",   &mCheckCmd,   PropertyDef::Flag_ConfigMandatory);
		_Add(data, "enableCmd",  &mEnableCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "disableCmd", &mDisableCmd, PropertyDef::Flag_ConfigMandatory);
	}

	// UINode
	ToggleButtonUINode(const HNode* hNode, const InitData& init)
		: BaseButtonUINode(hNode, init)
	{
		// our caller checks mIsDynamic, so we need to set it here (or ctor)
		mIsDynamic = true;
	}

	virtual void _CreateControls(UIFactory* uiFactory) override
	{
		UINode::_CreateControls(uiFactory);

		mButton = uiFactory->CreateToggleButton();

		#ifdef USE_BINDING
		PropertyBinding::Bind(this, &mText,    mButton, &mButton->mLabel,   false);
		PropertyBinding::Bind(this, &mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
		#endif
	}

	// implementation note:
	// - Toggles used the original class design, where Refresh created a clone of the class,
	//   ran refresh on it on the worker thread, then did a copy back on the main thread.
	// - In an attempt to reduce copying, UINode runs the worker update on the live data.
	//   However, this means state is updated immediately and also risks threading issues.
	// - We workaround the threading issues with mDataMutex, but the UIControl state
	//   will still be updated immediately due to the binding.
	//   Note that the UIControl state won't be copied back to gtk until the 
	//   refresh completes on the main thread though
	// - I toyed with the idea of 'lazy bindings', which are similar to bindings,
	//   but copied at a later date (eg. end of refresh). I don't think that helps us here,
	//   though maybe it's more useful when we can read from Sources
	virtual void Worker_Refresh() override
	{
		std::string cmd = mCheckCmd.Get();
	
		int ret = Exec::Run(cmd.c_str(), !TogglesNoisy);
		// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
		// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
		bool enabled = (ret == 0);
	
		if (TogglesNoisy)
			printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

		// note: USE_BINDING will propogate (Toggles just set the flag, but it was running from a clone)
		// but only update the UIControl data, no gtk logic will run
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);
			//sleep(4); // enable and breakpoint lock in Static_UINode_Callback, confirms other thread will wait
			mEnabled.Set(enabled);
		}			
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		bool pressed;
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);
			pressed = mEnabled.Get();
		}

		const char* cmd = pressed ? mEnableCmd.Get() : mDisableCmd.Get();
	
		int ret = Exec::Run(cmd, !TogglesNoisy);
	
		if (TogglesNoisy)
			printf("Toggles: click: %s returned %d\n", cmd, ret);
	
		// note: we'll leave the button state in the 'new' state and assume it worked
		// rather than Refresh()ing now
	}

	// properties
	BoolPropertyData        mEnabled = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mEnableCmd;
	FixedStringPropertyData mDisableCmd;
};

//
// generic button/slider ui node which reads data from a {Source,Device} pair
// intent is this replaces DeviceLayoutNode
//

struct DeviceUINode : UINode, Refreshable
{
	// static
	static const char* Static_GetNodeName() { return "uidevice"; }

	// Reflectable
	virtual THash GetType() const override { return 'LDEV'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
	}

	// UINode
	DeviceUINode(const HNode* hNode, const InitData& init)
		: UINode(hNode, init)
	{
	}

	// this needs to run
	// - not inside the ctor, or Load() as both are run during test init and legit init
	// - so we have this crufty function
	virtual void PostLoad(const HNode& hNode, const InitData& init) override
	{
		// - this will go through the registered 'Source's, find one matching our node (which is going to be a problem cuz it'll clash)
		//   and use it to create a Device which can be a target for updates during Refresh
		// - it can actually create a SourceDevice or ReaderDevice, but we're expecting a SourceDevice
		// - the SourceDevice we created will be registered via refresh.AddSourceDevice()
		// - when a refresh completes it calls LiveDevice::Static_RefreshCompleted() with the results
		//   which updates any 'LiveDevice's then deletes the Device
		//   so we need to get something in first to catch ours
		const char* sourceName = hNode.GetValue("source");
		bool ok = CreateRefreshableDevice(this, sourceName, &hNode, init.mRefresh); // set (our) Refreshable.mDevice
		assert(ok);
	}

	virtual void _CreateControls(UIFactory* uiFactory) override
	{
		UINode::_CreateControls(uiFactory);

		mButton = uiFactory->CreateToggleButton();
		mButton->mEnabled = false;

		mSlider = uiFactory->CreateSlider();
		mSlider->mEnabled = false;

		if (mDevice->GetType() == 'DNES')
		{
			NestSource* nestSource = (NestSource*)mDevice->mOwner;

			float sliderMin, sliderMax, sliderStep;
			nestSource->GetSliderRanges(sliderMin, sliderMax, sliderStep);

			mSlider->mMin.Set(sliderMin);
			mSlider->mMax.Set(sliderMax);
			mSlider->mStep.Set(sliderStep);
		}

		// we bind our properties to the control data, but tbh possibly we could bind directly from the Refreshable::mDevice
		#ifdef USE_BINDING
		BasicDevice* basicDevice = (BasicDevice*)mDevice;
		PropertyBinding::Bind(basicDevice, &basicDevice->mName,    mButton, &mButton->mLabel,   /*USE_BINDING_BIDIRECTIONAL*/false); // BasicDeviceUI passes false here
		PropertyBinding::Bind(basicDevice, &basicDevice->mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
		PropertyBinding::Bind(basicDevice, &basicDevice->mValue,   mSlider, &mSlider->mValue,   USE_BINDING_BIDIRECTIONAL);
		if (mDevice->GetType() == 'DNES')
		{
			NestDevice* nestDevice = (NestDevice*)mDevice;
			PropertyBinding::Bind(nestDevice, &nestDevice->mSuffix, mButton, &mButton->mLabelSuffix, false);
		}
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
		// it also means we didn't call RefreshHandler::AddUINode(this) so we won't get a call to Static_MainUpdate(this)
		// which would call our UINode::Main_Update()
		// so we need to trigger a ui -> gtk update ourselves, which we can do here, as we're on the main thread
		Main_Update(); // TODO: should use Static_MainUpdate() instead?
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

	virtual void ModifyDeviceMessage(DeviceMessage& message)
	{
		if (mDevice->GetType() == 'DNES')
		{
			NestDevice* nestDevice = (NestDevice*)mDevice;
			NestSource* nestSource = (NestSource*)nestDevice->mOwner;
			nestSource->UIChangedDeviceProperty(*nestDevice, message);
			//printf("device:%d button:%d\n", nestDevice->mEnabled.Get(), mButton->mPressed.Get());
		}
	}

	// properties (none: we use ones from Device)

	// controls
	UIToggleButton* mButton;
	UISlider*       mSlider;
};
/* untested
//
// custom impl per NestDeviceUI
// - this basic implementation is really only moving the logic 
//   from a BasicDeviceUI derived to a DeviceUINode derived class
// - per comments below, i suspect quite a bit of this could be moved into NestSource
//

struct NestDeviceUINode : DeviceUINode
{
	// static
	static const char* Static_GetNodeName() { return "nestuidevice"; }

	// Reflectable
	virtual THash GetType() const override { return 'NEST'; }

	// UINode
	NestDeviceUINode(const HNode* hNode, const InitData& init)
		: DeviceUINode(hNode, init)
	{
	}

	// Refreshable
	virtual void Refreshed()
	{
		NestDevice* device = (NestDevice*)mDevice;

		// read properties
		const float current = device->mCurrent.Get();
		const float target  = device->mValue.Get();

		// update ui
		UIToggleButton& uiButton = *mButton;
		UISlider& uiSlider = *mSlider;

		uiButton.mPressed.Set(mDevice->mValid ? (target > current) : false); // could abstract this into NestSource itself?
		UpdateText(uiButton, current);

		uiSlider.mMin.Set(TempMin);
		uiSlider.mMax.Set(TempMax);
		uiSlider.mStep.Set(TempStep);

		// call base *after* as it calls Main_Update()
		// possibly we could abstract this behaviour by wrapping in another virtual and always doing this at the end
		DeviceUINode::Refreshed();
	}

	// i suspect this could also be abstracted inside NestSource, providing
	// - we are prepared to tie that class to DeviceMessage (which seems reasonble).
	// - we can somehow get the ui state (eg. supplying a modified device)
	// i think we could even add a 'label' property and move the text logic in there
	virtual void ModifyDeviceMessage(DeviceMessage& message) override
	{
		NestDevice* device = (NestDevice*)mDevice;

		const float current = device->mCurrent.Get();

		// read ui
		UIToggleButton& uiButton = *mButton;
		UISlider& uiSlider = *mSlider;
		bool enabled;
		float target;

		if (message.mChangedProperty == &mButton->mPressed)
		{
			// read ui
			enabled = uiButton.mPressed.Get();
			target = enabled ? TempMax : TempMin;

			// update other ui elements
			uiSlider.mValue.Set(target);
			UpdateText(uiButton, current);

			// update other device property
			device->mValue.Set(target);

			// setup message (curio: we change the event type)
			message.mChangedProperty = &device->mValue;
		}
		else if (message.mChangedProperty == &mSlider->mValue)
		{
			// read ui
			target = uiSlider.mValue.Get();
			enabled = (target > current);

			// update other ui elements
			uiButton.mPressed.Set(enabled);
			UpdateText(uiButton, current);

			// update other device property
			device->mEnabled.Set(enabled);

			// NestDeviceUI::UIControlStateChangedUpdateDevice() set mChangedProperty, that is redundant here
		}
	}

private:
	const float TempMin = 9.0f;
	const float TempMax = 22.0f; // should be in the .ini
	const float TempStep = 1.0f;

	void UpdateText(UIButton& uiButton, float current) const
	{
		if (mDevice->mValid)
		{
			char text[256];
			sprintf(text, " (%d)", (int)current);
			uiButton.mLabelSuffix.Set(text);
		}
	}	
};
*/
//
//
//

//UINode* CreateUINode(const HNode& hNode)
UINode* UINode::Static_CreateChildFrom(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init, bool isTestCreate)
{
	UINode* ret = nullptr;

	// if nothing else, we can macro this
	if (hNode->mName == LabelUINode::Static_GetNodeName())
		ret = parentLayoutNode->CreateChild<LabelUINode>(hNode, init);
	else if (hNode->mName == ButtonUINode::Static_GetNodeName())
		ret = parentLayoutNode->CreateChild<ButtonUINode>(hNode, init);
	else if (hNode->mName == ToggleButtonUINode::Static_GetNodeName())
		ret = parentLayoutNode->CreateChild<ToggleButtonUINode>(hNode, init);
	/*else if (hNode->mName == NestDeviceUINode::Static_GetNodeName())
		ret = parentLayoutNode->CreateChild<NestDeviceUINode>(hNode, init);*/
	else if (hNode->mName == DeviceUINode::Static_GetNodeName())
		ret = parentLayoutNode->CreateChild<DeviceUINode>(hNode, init);

	if (ret)
		ret->Load(*hNode);

	if (isTestCreate == false) // TODO: missing 'ret' check, eg. put inside previous 'if'
	{
		ret->PostLoad(*hNode, init);

		// since we're not called from Static_IsValid(), 
		// we're a legit create rather than a test create
		// so it's safe to do things which might be fiddly to undo
		ret->RegisterForRefresh(init.mRefresh);
	}

	return ret;
}

const bool UINode::Static_IsValid(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init)
{
	if (UINode* dummy = Static_CreateChildFrom(hNode, parentLayoutNode, init, true))
	{
		// undo CreateChild()
		std::vector<LayoutNode*>& vec = parentLayoutNode->mChild;
		std::vector<LayoutNode*>::iterator iter = std::find(vec.begin(), vec.end(), dummy);
		assert(iter != vec.end());
		vec.erase(iter);

		delete dummy;

		return true;
	}

	return false;
}

// DeviceFactory implementations manage a custom owner, our needs are fairly simple so just use one
class UINodeMessageHandler : public MessageHandler
{
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> sharedMessage, MessageWorkerData* workerData, float& outRequeueDelay)
	{
		Message* message = sharedMessage.get();
		UINodeMessage* nodeMessage = reinterpret_cast<UINodeMessage*>(message);
		assert(nodeMessage);
	
		UINode* node = nodeMessage->mNode;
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

void Static_UINode_Callback(void* param, UIControl* control)
{
	// LiveDevice::Static_DeviceCommon(void* param, UIControl* control)
	if (gInCallback)
		return;

	UINode* uiNode = (UINode*)param;

	// void LiveDevice::ProcessEvent(UIControl* control)
	UINodeMessage* message = new UINodeMessage(&gUINodeMessageHandler);

	// read Gtk state into abstract UIState
	{
		std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);
		gUIMain->CopyNativeToUIControl(uiNode->mControls);
	}

	// set a default and check it wasn't null
	message->mNode = uiNode;
	message->mChangedProperty = control->GetEventProperty();
	assert(message->mChangedProperty != nullptr);

	// call event handler, which can adjust message however it likes, or null it
	uiNode->UIEvent(control, *message);

	// LiveDevice::ProcessEvent() copied UIControl state to GTK state here.
	// in practice, i don't think much modified state directly in the event handler,
	// it was more common in the worker
	uiNode->Main_Update(); // contradict above comment: nest needs it :P

	if (message->mChangedProperty)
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

//void UINode_CreateControls(UINode* uiNode, UIFactory::State* globals)
bool UINode::CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls)
{
	// hack: globals setup
	globals.mCallbackFunction = Static_UINode_Callback;
	globals.mCallbackParam = this;
	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->SetState(&globals);

	_CreateControls(uiFactory);

	// clear handler set in base _CreateControls
	uiFactory->SetControlCreatedHandler(nullptr);

	// remaning code was moved from UINodeLayoutNode::CreateControls():

	for(UIControl* control : mControls)
		outControls.push_back(control);

	// hacky update call, should be <somewhere else>
	// - UINode properties -> UIControl properties
	Main_Update();
	// - ?
	gUIMain->ApplyLayout(mControls);
	// - UIControl properties -> GTK
#if 0
	gUIMain->CopyUIControlToNative(mControls);
#else // if we call via Main_Update(), we also get the gInCallback set/clear, per the original LiveDevice::CopyUIControlToNative()
	Main_Update();
#endif	

	return true;
}

void UINode::Static_MainUpdate(UINode* uiNode)
{
	// Main_Update() calls CopyUIControlToNative(), which definitely needs guarding.
	// i've chosen to guard the whole update, which is possibly excessive - callers could do this themselves
	std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);
	uiNode->Main_Update();
}
