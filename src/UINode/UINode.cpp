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

void UINode::Load(const HNode& hNode)
{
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
	}

	// UINode
	LabelUINode()
	{
	}

	virtual void Load(const HNode& hNode) override
	{
		UINode::Load(hNode);

		if (const char* value = hNode.GetValue("text"))
			mText.Set(value);
		if (const char* value = hNode.GetValue("getCmd"))
		{
			mGetCmd.Set(value);
			mIsDynamic = true;
		}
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

struct ButtonUINode : UINode
{
	// static
	static const char* Static_GetNodeName() { return "uibutton"; }

	// Reflectable
	virtual THash GetType() const override { return 'LBUT'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "clickCmd",    &mClickCmd,    PropertyDef::Flag_ConfigMandatory);
	}

	// UINode
	ButtonUINode()
	{
	}

	virtual void Load(const HNode& hNode) override
	{
		UINode::Load(hNode);

		if (const char* value = hNode.GetValue("text"))
			mText.Set(value);
		if (const char* value = hNode.GetValue("clickCmd"))
			mClickCmd.Set(value);
	}

	virtual void CreateControls(UIFactory* uiFactory) override
	{
		UINode::CreateControls(uiFactory);

		mButton = uiFactory->CreateButton();
	}

	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override
	{
		printf("ButtonUINode::UIEvent\n");
	}

	virtual void Worker_Message(const UINodeMessage& Message) override
	{
		printf("ButtonUINode::Worker_Message\n");
	}

	virtual void Main_Update() override
	{
		mButton->mLabel.Set(mText.Get());

		UINode::Main_Update();
	}	

	// properties
	FixedStringPropertyData mText;
	FixedStringPropertyData mClickCmd;

	// controls
	UIButton* mButton;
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

	if (ret)
		ret->Load(hNode);

	return ret;
}

// very simple case of MessageHandler
class UINodeMessageHandler : public MessageHandler
{
	// see bool DeviceFactory::Worker_HandleMessage(std::shared_ptr<Message> sharedMessage, MessageWorkerData* workerData, float& outRequeueDelay)
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> sharedMessage, MessageWorkerData* workerData, float& outRequeueDelay)
	{
		Message* message = sharedMessage.get();
		UINodeMessage* nodeMessage = reinterpret_cast<UINodeMessage*>(message);
		assert(nodeMessage);
	
		//DeviceMessageWorkerData* deviceWorkerData = reinterpret_cast<DeviceMessageWorkerData*>(workerData);
		//assert(deviceWorkerData);
		//return Worker_HandleDeviceMessage(*deviceMessage, *deviceWorkerData, outRequeueDelay);

		UINode* node = nodeMessage->mNode;
		node->Worker_Message(*nodeMessage);

		return true; // TODO: see MessageHandler::Worker_HandleMessage() comment
	}
	virtual std::string Worker_Describe() const
	{
		// TODO: probably something like DeviceMessage::Describe()
		return "plap";
	}
} gUINodeMessageHandler;

void Static_UINode_Callback(void* param, UIControl* control)
{
	// LiveDevice::Static_DeviceCommon(void* param, UIControl* control)
	UINode* uiNode = (UINode*)param;

	// void LiveDevice::ProcessEvent(UIControl* control)
	UINodeMessage* message = new UINodeMessage(&gUINodeMessageHandler);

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
