#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Loader/Main.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "Device/Refresh.h" // not ideal
#include "Message/MessageHandler.h"
#include "Message/MessageWorker.h"
#include "Loader/Layout/Node/UI/Control/LabelUILayoutNode.h"
#include "Loader/Layout/Node/UI/Control/ButtonUILayoutNode.h"
#include "Loader/Layout/Node/UI/Control/SliderUILayoutNode.h"
#include "Loader/Layout/Node/UI/Control/SelectUILayoutNode.h"
#include "Loader/Layout/Node/UI/Control/ImageUILayoutNode.h"
#include "Loader/Layout/Node/UI/Device/BasicDeviceUILayoutNode.h"
#include "Modules/Module.h"
#include "Util/ParseText.h"
#include <unistd.h>

//
//
//

static UIMain* gUIMain; // hack: ideally UIMain would be passed to things which need it
static bool gInCallback; // prevent callbacks firing when we update ui
std::vector<UILayoutNode*> UILayoutNode::gTickables;

//
//
//

void UILayoutNode::Static_SetUIMain(UIMain* uiMain)
{
	gUIMain = uiMain;
}

// load Properties specified in HNodes
bool UILayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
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
	// dynamic nodes will get a Static_PostRefresh() callback from Refresh system
	if (mIsDynamic)
		refresh.AddUINode(this, mUpdateFrequency);

	if (mIsTickable)
	{
		assertm(std::find(gTickables.begin(), gTickables.end(), this) == gTickables.end(), "Tickable registered multiple times");
		gTickables.push_back(this);
	}

	// regardless we need a Worker, to dispatch our queued ui events
	mWorker = refresh.GetWorker(mUpdateFrequency);
}

void UILayoutNode::PostAttach()
{
	gUIMain->PostAttach(mControls);
}

void UILayoutNode::Static_PostRefresh(UILayoutNode* uiNode)
{
	uiNode->ManuallyCopyNonPropertyDataToUIControls();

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

	if (mIsTickable)
	{
		// remove from mTickable
		// note if we never got as far as RegisterForRefresh(), eg. if construction/load failed, it won't be in the list - this isn't fatal
		std::vector<UILayoutNode*>::iterator iter = std::find(gTickables.begin(), gTickables.end(), this);
		if (iter != gTickables.end())
			gTickables.erase(iter);
	}
}

void UILayoutNode::Static_Tick()
{
	for(UILayoutNode* node : gTickables)
		node->Tick();
}

// this could be a virtual, but for now this call is all we need
// ie. same functionality as refresh, but without the cost
void UILayoutNode::Tick()
{
	Static_PostRefresh(this);
}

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
	if (gInCallback)
		return;

	UILayoutNode* uiNode = (UILayoutNode*)param;
	UINodeMessage* message = new UINodeMessage(&gUINodeMessageHandler);

	// read Gtk state into abstract UIState
	{
		std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);
		gUIMain->CopyNativeToUIControl(uiNode->mControls);
	}

	// set a default and check it wasn't null
	message->mNode = uiNode;
	message->mChangedControl = control;

	// call event handler, which can adjust message however it likes, or null mChangedProperty
	uiNode->UIEvent(control, *message);

	uiNode->CopyUIControlToNative();

	if (message->mChangedControl)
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

	//
	// layout
	//

	UIBoxContainer::Setup setup;
	// container quirk: our parent may already be set to fill, but we also have a container which needs setting
	int numControlsToAdd = 0;
	for(UIControl* control : mControls)
		if (control != mControls[0] && gUIMain->ControlNeedsContainerAdd(control))
			numControlsToAdd++;
	const bool fill = (mPackingForParent.mFill && numControlsToAdd == 1) || mRootPackingFill;
	// add the controls we just created (ie. not the root) to outControls
	// we'll also AddChild() them, so they're ready to be parented to the UIFrame in the ApplyLayout() call
	for(UIControl* control : mControls)
		if (control != mControls[0] && gUIMain->ControlNeedsContainerAdd(control))
		{
			outControls.push_back(control);
			setup.AddChild(control, fill, fill);
		}

	// currently this just results in gtk calls to set widget size requests.
	// - previously we were able to run container logic here too, because controls held their 'setup' state in a member.
	//   since that state is now managed externally (much cleaner scoping, but has to deal with
	//   containers having different setup struct types), we'll run that immedately after
	uiMain->ApplyLayout(mControls);

	// remaining container logic, taking container-specific struct type
	// - note that nodes which use their own containers (eg. MediaChooser) 
	//   are able to create the 'setup' themselves, as they know all their children during construction
	// - this means they are able to pass the 'setup' directly to the control construction methods
	//   (eg. UIFactory::CreateBoxContainer(orientation, setup))
	//   that constructor calls [the same] ContainerApply() method directly
	UIBoxContainer* root = (UIBoxContainer*)mControls[0];
	uiFactory->ContainerApply(*root, setup);

	//
	// state
	//

	if (mIsDynamic)
		SetControlsEnabled(false);

	// - Set any UIControl state which can't be done through bindings
	ManuallyCopyNonPropertyDataToUIControls();

	// - UIControl properties -> GTK
	CopyUIControlToNative(); 

	uiFactory->PopCallbackData();

	return true;
}

void UILayoutNode::SetControlsEnabled(bool enabled)
{
	if (enabled == false)
	{
		// startup disable: copy/paste from DeviceLayoutNode::CreateUI()
		for(UIControl* control : mControls)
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
	}
	else
	{
		for(UIControl* control : mControls)
			control->mEnabled = true;
	}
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

UILayoutNode* UILayoutNode::Static_Create(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init)
{
	UILayoutNode* ret = nullptr;

	if (Static_PrivateCreate(hNode, parentLayoutNode, &init, false, &ret))
		return ret;

	return nullptr;
}

bool UILayoutNode::Static_PrivateCreate(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData* init, bool bTest, UILayoutNode** outChildNode)
{
	UILayoutNode* ret = nullptr;
	bool bRecognised = true;

	// if nothing else, we can macro this (more preferably: we'd use registration macros instead)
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
	else if (ModuleRegistry::Static_CreateFromNodeFactory(hNode, parentLayoutNode, *init, bTest, &ret))
		;
	else if (hNode->mName == BasicDeviceUILayoutNode::Static_GetNodeName() || IsBasicSourceName(hNode->mName.c_str()))
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<BasicDeviceUILayoutNode>(hNode, *init);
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
