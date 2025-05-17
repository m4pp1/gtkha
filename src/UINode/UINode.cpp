#include "UINode/UINode.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "Device/Refresh.h" // not ideal
#include "Message/MessageHandler.h"
#include "Message/MessageWorker.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"

//
//
//

static UIMain* gUIMain;

void UINode::Static_SetUIMain(UIMain* uiMain)
{
	gUIMain = uiMain;
}

UINode::UINode()
	: mUpdateFrequency(RefreshHandler::DefaultUpdateFrequency)
{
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

	// TODO: serialize mUpdateFrequency
}

void UINode::RegisterForRefresh(RefreshHandler& refresh)
{
	if (mIsDynamic)
		refresh.AddUINode(this, mUpdateFrequency);

	mWorker = refresh.GetWorker(mUpdateFrequency);
}

void UINode::CreateControls(UIFactory* uiFactory)
{
	uiFactory->SetControlCreatedHandler(this);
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
	LabelUINode()
	{
	}

	virtual void Load(const HNode& hNode) override
	{
		UINode::Load(hNode);

		if (strlen(mGetCmd.Get()))
			mIsDynamic = true;
	}

	virtual void CreateControls(UIFactory* uiFactory) override
	{
		UINode::CreateControls(uiFactory);

		mLabel = uiFactory->CreateLabel();
		mLabel->mSizeX.Set(100);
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

	virtual void Main_Update() override
	{
		mLabel->mLabel.Set(mText.Get());

		UINode::Main_Update();
	}

	// properties
	FixedStringPropertyData mText;
	FixedStringPropertyData mGetCmd;

	// controls
	UILabel* mLabel;
};

struct BaseButtonUINode : UINode
{
	// Reflectable
	virtual THash GetType() const override { return 'LBUT'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "label",       &mText,        PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
	}

	// UINode
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override
	{
		printf("BaseButtonUINode::UIEvent\n");
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		printf("BaseButtonUINode::Worker_Message\n");
	}

	virtual void Main_Update() override
	{
		mButton->mLabel.Set(mText.Get());

		UINode::Main_Update();
	}	

	// properties
	FixedStringPropertyData mText;

	// controls
	UIButton* mButton;
};

struct ButtonUINode : BaseButtonUINode
{
	// static
	static const char* Static_GetNodeName() { return "uibutton"; }

	// Reflectable
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BaseButtonUINode::Reflect(data);

		_Add(data, "clickCmd",    &mClickCmd,    PropertyDef::Flag_ConfigMandatory);
	}

	// UINode
	virtual void CreateControls(UIFactory* uiFactory) override
	{
		UINode::CreateControls(uiFactory);

		mButton = uiFactory->CreateButton();
	}

	// properties
	FixedStringPropertyData mClickCmd;
};

struct ToggleButtonUINode : BaseButtonUINode
{
	const bool TogglesNoisy = true;

	// static
	static const char* Static_GetNodeName() { return "uitogglebutton"; }

	// Reflectable
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BaseButtonUINode::Reflect(data);

		//TODO:_Add(data, "enabled",    &mEnabled,    PropertyDef::Flag_ConfigIgnore);
		//TODO:_Add(data, "checkCmd",   &mCheckCmd,   PropertyDef::Flag_ConfigMandatory);
		_Add(data, "enableCmd",  &mEnableCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "disableCmd", &mDisableCmd, PropertyDef::Flag_ConfigMandatory);
	}

	// UINode
	virtual void CreateControls(UIFactory* uiFactory) override
	{
		UINode::CreateControls(uiFactory);

		mButton = uiFactory->CreateToggleButton();
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		bool pressed = ((UIToggleButton*)mButton)->mPressed.Get();//TODO:bool pressed = mEnabled.Get();
		const char* cmd = pressed ? mEnableCmd.Get() : mDisableCmd.Get();
	
		int ret = Exec::Run(cmd, !TogglesNoisy);
	
		if (TogglesNoisy)
			printf("Toggles: click: %s returned %d\n", cmd, ret);
	
		// note: we'll leave the button state in the 'new' state and assume it worked
		// rather than Refresh()ing now
	}

	// properties
	//TODO:BoolPropertyData        mEnabled = BoolPropertyData(false);
	//TODO:FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mEnableCmd;
	FixedStringPropertyData mDisableCmd;
};

//
//
//

UINode* CreateUINode(const HNode& hNode)
{
	UINode* ret = nullptr;

	if (hNode.mName == LabelUINode::Static_GetNodeName())
		ret = new LabelUINode;
	else if (hNode.mName == ButtonUINode::Static_GetNodeName())
		ret = new ButtonUINode;
	else if (hNode.mName == ToggleButtonUINode::Static_GetNodeName())
		ret = new ToggleButtonUINode;

	if (ret)
		ret->Load(hNode);

	return ret;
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
	gUIMain->CopyNativeToUIControl(uiNode->mControls);

	// set a default and check it wasn't null
	message->mNode = uiNode;
	message->mChangedProperty = control->GetEventProperty();
	assert(message->mChangedProperty != nullptr);

	// call event handler, which can adjust message however it likes, or null it
	uiNode->UIEvent(control, *message);

	if (message->mChangedProperty)
	{
		MessageWorker* worker = uiNode->mWorker;
		assert(worker);

		worker->QueueMessage(message);
	}
}

void UINode_CreateControls(UINode* uiNode, UIFactory::State* globals)
{
	// hack: globals setup
	globals->mCallbackFunction = Static_UINode_Callback;
	globals->mCallbackParam = uiNode;
	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->SetState(globals);

	uiNode->CreateControls(uiFactory);

	// clear handler set in base CreateControls
	uiFactory->SetControlCreatedHandler(nullptr);
}
