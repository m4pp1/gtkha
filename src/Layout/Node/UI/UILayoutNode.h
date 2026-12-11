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
#include "Property/Reflectable.h"
#include "UI/UIFactory.h"
#include "Layout/Node/LayoutNode.h"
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

	virtual bool ContentsCompatible(const Message& other) const override
	{
		UINodeMessage& otherUINodeMessage = (UINodeMessage&)other;

		return
			mNode == otherUINodeMessage.mNode &&
			mChangedControl == otherUINodeMessage.mChangedControl;
	}
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override;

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

	virtual std::string Worker_DescribeRefreshable() const override;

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
	virtual bool Worker_Message(const UINodeMessage& message) { return true; }

	//
	// refresh (updating properties on worker thread)
	//

	friend class RefreshHandler;
	friend class RefreshThread;

	// - derived types set this before the end of Load() if they want to be registered Refreshable
	bool mIsDynamic = false;
	// - once registered, Refresh will set this
	MessageWorker* mWorker = nullptr;

	// - Refreshable causes this to be called, but we can ignore it
	virtual void RefreshStarted() override { }

	// - called from worker thread (via Refreshable), update local properties
	virtual void Worker_Refresh() override final;
	// - derived classes should implement this instead.
	//   the lock count guard prevents a refresh stomping on values set from the ui (and on their way to Worker_Message())
	//   note that the event queue and refresh are on the same thread, so refresh and events themselves cannot fight.
	virtual void Worker_InternalRefresh() {}

	// - helper to be called from any RefreshComplete() implementations which use sourceDevice
	//   (alternatively we could implement the check in RefreshComplete, mark it 'final' and call another virtual)
	bool CanApplyResults() const { return mLockCount == 0; }

	// - called on main thread from tick: copy any updated property data to mControls[].
	//   derived classes should call base update *after* they've updated
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) override;

	// mutex for properties of this class and UIControl[]: try to lock minimally
	// eg. in Worker_Refresh() slowly build your results, then lock around property writes at the end
	std::recursive_mutex mDataMutex;

	// additional guard mechanism for between 'ui event is queued' and 'ui command has been processed on worker'
	// when we don't want to update state from a RefreshComplete(), as we consider the locally changed state to be more accurate
	int mLockCount = 0;

	// nodes which are managed by other nodes need to have a consistent lock order for their mutexes
	virtual std::recursive_mutex* GetParentDataMutex() { return nullptr; }

	//
	// Tickable
	//
	virtual void Main_Tick(float dt) override;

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

private:
	static bool Static_PrivateCreate(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData* init, bool bTest, UILayoutNode** outChildNode);

	// ControlCreatedHandler implementation
	virtual void ControlCreated(UIControl* control) override;

	// all UINodes should call this, but internally we'll register conditionally
	void RegisterForRefresh(RefreshHandler& refresh);

	// handles 'greying' of controls which are still fetching their state
	void SetControlsEnabled(bool enabled);

	std::string mFileAndLine;
};
