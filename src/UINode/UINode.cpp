#include "UINode/UINode.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "Device/Refresh.h" // not ideal
#include "Message/MessageHandler.h"
#include "Message/MessageWorker.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"
#include <unistd.h>

//
//
//

static UIMain* gUIMain;

void UINode::Static_SetUIMain(UIMain* uiMain)
{
	gUIMain = uiMain;
}

UINode::UINode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
	, mUpdateFrequency(RefreshHandler::DefaultUpdateFrequency)
{
	// TODO: serialize mUpdateFrequency??

	RegisterForRefresh(init.mRefresh); // TODO: this should not be here, if we're going to use the ctor to 'try' to create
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
	// note: LiveDevice::CopyUIControlToNative sets a flag around this call
	//       to prevent LiveDevice::Static_DeviceCommon() from stomping code assigned data over refresh data
	gUIMain->CopyUIControlToNative(mControls);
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
//
//

//UINode* CreateUINode(const HNode& hNode)
UINode* UINode_CreateChildFrom(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init)
{
	UINode* ret = nullptr;

	if (hNode->mName == LabelUINode::Static_GetNodeName())
		ret = parentLayoutNode->CreateChild<LabelUINode>(hNode, init);
	else if (hNode->mName == ButtonUINode::Static_GetNodeName())
		ret = parentLayoutNode->CreateChild<ButtonUINode>(hNode, init);
	else if (hNode->mName == ToggleButtonUINode::Static_GetNodeName())
		ret = parentLayoutNode->CreateChild<ToggleButtonUINode>(hNode, init);

	if (ret)
		ret->Load(*hNode);

	return ret;
}

const bool UINode::Static_IsValid(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init)
{
	#if 0 // TODO: fails something to do with parentLayoutNode
	if (UINode* dummy = UINode_CreateChildFrom(hNode, parentLayoutNode, init))
	{
		delete dummy;
		return true;
	}
	#else // so we'll go with this for now (ie. this duplicates the checks in UINode_CreateChildFrom)
	if (hNode->mName == LabelUINode::Static_GetNodeName())
		return true;
	else if (hNode->mName == ButtonUINode::Static_GetNodeName())
		return true;
	else if (hNode->mName == ToggleButtonUINode::Static_GetNodeName())
		return true;
	#endif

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

	if (message->mChangedProperty)
	{
		MessageWorker* worker = uiNode->mWorker;
		assert(worker);

		worker->QueueMessage(message);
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
	gUIMain->CopyUIControlToNative(mControls);

	return true;
}

void UINode_MainUpdate(UINode* uiNode)
{
	// Main_Update() calls CopyUIControlToNative(), which definitely needs guarding.
	// i've chosen to guard the whole update, which is possibly excessive - callers could do this themselves
	std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);
	uiNode->Main_Update();
}
