// likely we ultimately rename this to LayoutNode to disambiguate it from UIControl
// but for now LayoutNode is already taken by some wip
#pragma once
#include "common.h"
#include "Message/Message.h"
#include "Property/PropertyReflect.h"
#include "UI/UIFactory.h"
#include "Loader/Layout/Node/LayoutNode.h"
#include <mutex>

struct HNode;
class  UILayoutNode;
class  RefreshHandler;
class  UIMain;
class  MessageWorker;

struct UINodeMessage : Message
{
	UINodeMessage(MessageHandler* handler) : Message(handler) {}

	virtual bool ContentsCompatible(const Message& other) const override { return false; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "dummy"; }

	UILayoutNode* mNode;
	const PropertyData* mChangedProperty;
};

// node in visual hierarchy
class UILayoutNode : public Reflectable, public LayoutNode, public ControlCreatedHandler
{
public:
	static void Static_LayoutLoad(const HNode* hNode, UILayoutNode* lNode, const LayoutNode::InitData& init)
	{
	}

	UILayoutNode(const HNode* hNode, const InitData& init);
	~UILayoutNode();

	//
	static void Static_SetUIMain(UIMain* uiMain);

	// TODO: idk what happens with this
	static const bool Static_IsValid(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init);
	static UILayoutNode* Static_CreateChildFrom(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init, bool testCreate = false);

	// populate local Properties from layout
	virtual void Load(const HNode& hNode);

	// tbh this is fudgey, we need something which is called when we know it's a legit create, not a test create
	virtual void PostLoad(const HNode& hNode, const InitData& init) {}

	// ControlCreatedHandler implementation
	virtual void ControlCreated(UIControl* control) override
	{
		mControls.push_back(control);
	}

	// all UINodes should call this, but internally we'll register conditionally
	void RegisterForRefresh(RefreshHandler& refresh);

	// TODO: create container
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;

	// populate mControls[]
	virtual bool CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls) override; // LayoutNode method
	virtual void _CreateControls(UIFactory* uiFactory); // TODO: temp legacy method until we migrate to using CreateControls() directly

	virtual void PostAttach() override;

	// called from worker thread, update local properties (TODO: refreshable?)
	virtual void Worker_Refresh() {}

	// called from ui, populate a message which will later be serviced on worker
	// only implement this if you want to change this behaviour, otherwise: just implement Worker_Message()
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) {}

	// called from worker thread
	virtual void Worker_Message(const UINodeMessage& message) {}

	// called on main thread from tick: copy any updated property data to mControls[]
	// derived classes should call base update *after* they've updated
	static void Static_MainUpdate(UILayoutNode* uiNode); // external callers should use this, consider Main_Update() as private.
	virtual void Main_Update();

	static void Static_Control_Callback(void* param, UIControl* control);

	bool mIsDynamic = false;
	MessageWorker* mWorker = nullptr;
	float mUpdateFrequency;
	// mutex for properties of this class and UIControl[]: try to lock minimally
	// eg. in Worker_Refresh() slowly build your results, then lock around property writes at the end
	std::recursive_mutex mDataMutex;
	// unlike Source, we update our own state directly from Worker_Refresh()
	// rather than creating a new Device during refresh and copying the result out at the end (guarding the copy with a 'mData.mValid' check).
	// if a command is queued (which would modify state) we should skip refresh logic, as it's likely to corrupt the current state.
	// i _think_ we still need mDataMutex.
	int mLockCount = 0;
};
