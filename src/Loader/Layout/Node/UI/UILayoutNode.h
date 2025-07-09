// specialisation of LayoutNode for UINodeMessage
// - tie us to UINodeMessage structure
// - interactive LayoutNodes will inherit from this
// - unlike the Source/Device/DeviceUI design (suitable for gathering state for multiple Devices in a single call)
//   we only need a single class for a single 'thing'
// - per Device, we are still Reflectable, and reflection can be used to bind controls to our Properties,
//   but it's also possible to just create controls and set data on them without Properties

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

// for derived UILayoutNode classes
struct UINodeMessage : Message
{
	UINodeMessage(MessageHandler* handler) : Message(handler) {}

	virtual bool ContentsCompatible(const Message& other) const override { return false; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "dummy"; }

	UILayoutNode* mNode;
	const UIControl* mChangedControl;
};

// UILayout node in visual hierarchy
class UILayoutNode : public Reflectable, public LayoutNode, public ControlCreatedHandler
{
public:
	static bool Static_SupportsName(const HNode* hNode);
	static UILayoutNode* Static_Create(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init);

	UILayoutNode() : LayoutNode() {}
	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;
	~UILayoutNode();

	static void Static_Tick();

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual bool CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls) override final;
	virtual void PostAttach() override;

protected:
	//
	// ui event
	//

	friend class UINodeMessageHandler;

	// - callback we register with 'UIControl's (ie. gtk)
	static void Static_Control_Callback(void* param, UIControl* control);
	// - populate a message which will later be serviced on worker
	//   only implement this if you need to change behaviour (eg. DeviceUILayoutNode).
	//   otherwise: just implement Worker_Message()
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) {}
	// - processing to run on worker thread
	virtual void Worker_Message(const UINodeMessage& message) {}

	//
	// refresh (updating properties on worker thread)
	//

	friend class RefreshHandler;
	friend class RefreshThread;

	// - derived types set this before the end of Load() if they want to be registered Refreshable
	bool mIsDynamic = false;
	// - once registered, Refresh will set this
	MessageWorker* mWorker = nullptr;

	// - called from worker thread, update local properties (TODO: refreshable?)
	virtual void Worker_Refresh() { SetControlsEnabled(true); }

	// - called on main thread from tick: copy any updated property data to mControls[].
	//   derived classes should call base update *after* they've updated
	static void Static_PostRefresh(UILayoutNode* uiNode); // external callers should use this, CopyUIControlToNative() is internal

	// mutex for properties of this class and UIControl[]: try to lock minimally
	// eg. in Worker_Refresh() slowly build your results, then lock around property writes at the end
	std::recursive_mutex mDataMutex;
	// unlike Source, we update our own state directly from Worker_Refresh()
	// rather than creating a new Device during refresh and copying the result out at the end (guarding the copy with a 'mData.mValid' check).
	// if a command is queued (which would modify state) we should skip refresh logic, as it's likely to corrupt the current state.
	// i _think_ we still need mDataMutex.
	int mLockCount = 0;

	//
	// tickable: cheaper version of 'refresh'
	// - happens on main thread, so must be quick
	// - only things which set mIsTickable early will be ticked
	//

	void Tick();
	bool mIsTickable = false; 
	static std::vector<UILayoutNode*> gTickables;

	//
	// other
	//

	// derived classes should implement this, instead of CreateControls() - which is marked 'final'.
	// by implementing code here, we ensure the UIFactory's ControlCreatedHandler is set to 'this',
	// meaning you can freely create UIControls from the UIFactory and they are automatically added to our mControls[]
	virtual void InternalCreateControls(UIFactory* uiFactory) {}

	// not all members of UIControls (eg. image: binary data, or listbox & select: structs and arrays),
	// are Properties, so that data can't be copied using bindings.
	// this means that classes using those controls need a local representation of that data to then
	// copy to the UIControl
	// in these cases, derived classes can copy that state to the UIControl here
	virtual void ManuallyCopyNonPropertyDataToUIControls() {}

	// proxy to UIMain::CopyUIControlToNative()
	// - since this is called from static methods, it makes those calls less clunky
	void CopyUIControlToNative();

	// if set, all non-root controls will be added to the root with 'fill' packing.
	// alternatively, you can set mParentFill on the specific controls which should use 'fill' packing
	// #fill
	bool mRootPackingFill = false; // see also mPackingForParent.mFill

private:
	static bool Static_PrivateCreate(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData* init, bool bTest, UILayoutNode** outChildNode);

	// ControlCreatedHandler implementation
	virtual void ControlCreated(UIControl* control) override
	{
		mControls.push_back(control);
	}

	// all UINodes should call this, but internally we'll register conditionally
	void RegisterForRefresh(RefreshHandler& refresh);

	// handles 'greying' of controls which are still fetching their state
	void SetControlsEnabled(bool enabled);

private:
	float mUpdateFrequency;
};
