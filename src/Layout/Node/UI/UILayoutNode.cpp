#include "Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "Device/SourceMain.h"
#include "Refresh/Refresh.h" // not ideal
#include "Message/MessageHandler.h"
#include "Message/MessageWorker.h"
#include "Layout/Node/UI/Control/LabelUILayoutNode.h"
#include "Layout/Node/UI/Control/Button/ButtonUILayoutNode.h"
#include "Layout/Node/UI/Control/Button/ToggleButtonUILayoutNode.h"
#include "Layout/Node/UI/Control/Button/RadioButtonUILayoutNode.h"
#include "Layout/Node/UI/Control/SliderUILayoutNode.h"
#include "Layout/Node/UI/Control/SelectUILayoutNode.h"
#include "Layout/Node/UI/Control/ImageUILayoutNode.h"
#include "Layout/Node/UI/Control/TreeViewUILayoutNode.h"
#include "Layout/Node/UI/Compound/LabelSliderUILayoutNode.h"
#include "Layout/Node/UI/Compound/ToggleSliderUILayoutNode.h"
#include "Layout/Node/UI/Compound/BasicDeviceUILayoutNode.h"
#include "Modules/Module.h"
#include "Util/ParseText.h"
#include <unistd.h>

//
//
//

// load Properties specified in HNodes
bool UILayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	// store an identifiable origin of where this node was created
	mFileAndLine = hNode->GetID();

	// pass 1: standard parsing and gather mandatoryViolations
	std::vector<PropertyDef> mandatoryViolations;
	const char* label = nullptr;
	const Reflectable::TypeInfo& reflectionData = GetTypeInfo();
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
			mandatoryViolations.push_back(def);
	}

	// pass 2: confirm mandatoryViolations still apply after all properties parsed
	bool error = false;
	for(PropertyDef& def : mandatoryViolations)
		if (DynamicIsMandatoryPropertyStillMandatory(def))
		{
			printf("%s: missing param from section=%s (label=%s)\n", def.mName, hNode->GetID(), label);
			error = true;
		}
	assert(!error);
	return (error == false);
}

std::string UILayoutNode::Worker_DescribeRefreshable() const
{
	return mFileAndLine + "-" + LayoutNode::Worker_DescribeRefreshable();
}

void UILayoutNode::RegisterForRefresh(RefreshHandler& refresh)
{
	// dynamic nodes will get a Static_PostRefresh() callback from Refresh system
	if (mIsDynamic)
		refresh.AddSimpleRefreshable(this, mUpdateFrequency);

	// regardless we need a Worker, to dispatch our queued ui events
	mWorker = refresh.GetWorker(mUpdateFrequency);
}

void UILayoutNode::PostAttach()
{
	gUIMain->PostAttach(mControls);
}

void UILayoutNode::Worker_Refresh()
{
	std::lock_guard<std::recursive_mutex> lock(mDataMutex);

	SetControlsEnabled(true);

	if (mLockCount == 0)
	{
		Worker_InternalRefresh();
	}
}

void UILayoutNode::RefreshComplete(Device* sourceDevice, bool applyResults)
{
	// CopyUIControlToNative() calls CopyUIControlToNative(), which definitely needs guarding.
	// i've chosen to guard the whole update, which is possibly excessive - callers could do this themselves
	std::lock_guard<std::recursive_mutex> lock(mDataMutex);

	ManuallyCopyNonPropertyDataToUIControls();

	CopyUIControlToNative();
}

void UILayoutNode::CopyUIControlToNative()
{
	gUIMain->CopyUIControlToNative(mControls);
}

UILayoutNode::~UILayoutNode()
{
	if (mIsDynamic)
		RefreshHandler::Static_RemoveRefreshable(this);
}

void UILayoutNode::Main_Tick(float dt)
{
	RefreshComplete(nullptr, false);
}

//
// UI Events
//

constexpr bool LockDebug = false;

std::string UINodeMessage::Describe() const
{
	// simpler version of DeviceMessage::Describe()
	std::string text = mNode->mName + std::string(":") + FourCC(mChangedControl->GetType());
	const std::string& suffix = mChangedControl->mDebugName;
	if (suffix.size())
		text += "(" + suffix + ")";

	return text;
}

// DeviceFactory implementations manage a custom owner, our needs are fairly simple so just use a single one
class UINodeMessageHandler : public MessageHandler
{
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> sharedMessage, MessageWorkerData* workerData, float& outRequeueDelay)
	{
		Message* message = sharedMessage.get();
		UINodeMessage* nodeMessage = reinterpret_cast<UINodeMessage*>(message);
		assert(nodeMessage);
	
		UILayoutNode* node = nodeMessage->mNode;
		bool ok = node->Worker_Message(*nodeMessage);
		if (LockDebug) printf("lock dec\n");
		assert(node->mLockCount);
		node->mLockCount--;

		return ok;
	}
	virtual std::string Worker_Describe() const
	{
		// analagous to DeviceFactory::Worker_Describe(), but we don't have an owner to take a name from
		return "generic UINodeMessageHandler";
	}
} gUINodeMessageHandler;

void UILayoutNode::Static_Control_Callback(void* param, UIControl* control)
{
	UILayoutNode* uiNode = (UILayoutNode*)param;

	// if the node has a parent mutex, lock that first.
	// this may cause us to block (eg. if a refresh is in progress), but it's preferable to breaking
	std::recursive_mutex* parentMutex = uiNode->GetParentDataMutex();
	if (parentMutex)
		parentMutex->lock();

	// mutex lock for the scope of this method
	// - the queueing doesn't need it
	// - but everything else does
	std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);

	UINodeMessage* message = new UINodeMessage(&gUINodeMessageHandler);

	// read Gtk state into abstract UIState
	gUIMain->CopyNativeToUIControl(uiNode->mControls);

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

		if (worker->QueueMessage(message))
		{
			if (LockDebug) printf("lock inc %s\n", message->Describe().c_str());
			uiNode->mLockCount++; // only increase the lock count if we actually queued a new message
		}
		else
		{
			if (LockDebug) printf("lock null: recycled\n");
		}
	}
	else
	{
		// message was not queued, delete it
		delete message;
	}

	if (parentMutex)
		parentMutex->unlock();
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

	// wrap call to derived InternalCreateControls() with a temporary ControlCreatedHandler:
	// UIControls created within this method will call our ControlCreated() method,
	// letting us automatically add those controls to mControls[].
	// this is particularly helpful for DeviceUI classes, which create a lot
	{
		uiFactory->SetControlCreatedHandler(this);

		InternalCreateControls(uiFactory);

		uiFactory->SetControlCreatedHandler(nullptr);
	}

	//
	// layout
	//

	// add the controls we just created (ie. not the root, or any already contained) to outControls
	// we'll also AddChild() them, so they're ready to be parented to the Box in our ContainerApply() call
	UIBoxContainer::Setup setup;
	for(UIControl* control : mControls)
		if (control != mControls[0] && gUIMain->ControlNeedsContainerAdd(control))
		{
			outControls.push_back(control);

			const bool fill = control->mParentFill;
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
	uiMain->ContainerApply(*root, setup);

	//
	// state
	//

	if (mIsDynamic)
		SetControlsEnabled(false);

	// - Set any UIControl state which can't be done through bindings
	ManuallyCopyNonPropertyDataToUIControls();

	// - UIControl properties -> GTK
	//   we don't use a mutex lock for this occurrence as it's during startup
	CopyUIControlToNative(); 

	uiFactory->PopCallbackData();

	return true;
}

void UILayoutNode::ControlCreated(UIControl* control)
{
	// track in mControls[]
	mControls.push_back(control);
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
	else if (hNode->mName == RadioButtonUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<RadioButtonUILayoutNode>(hNode, *init);
	else if (hNode->mName == SliderUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<SliderUILayoutNode>(hNode, *init);
	else if (hNode->mName == SelectUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<SelectUILayoutNode>(hNode, *init);
	else if (hNode->mName == ImageUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<ImageUILayoutNode>(hNode, *init);
	else if (hNode->mName == TreeViewUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<TreeViewUILayoutNode>(hNode, *init);
	else if (hNode->mName == LabelSliderUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<LabelSliderUILayoutNode>(hNode, *init);
	else if (hNode->mName == ToggleSliderUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<ToggleSliderUILayoutNode>(hNode, *init);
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
