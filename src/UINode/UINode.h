// likely we ultimately rename this to LayoutNode to disambiguate it from UIControl
// but for now LayoutNode is already taken by some wip
#pragma once
#include "common.h"
#include "Message/Message.h"
#include "Property/PropertyReflect.h"
#include "UI/UIFactory.h"

struct HNode;
struct UINode;

struct UINodeMessage : Message
{
	UINodeMessage(MessageHandler* handler) : Message(handler) {}

	UINode* mNode;
	PropertyData* mChangedProperty;
};

// node in visual hierarchy
struct UINode : Reflectable
{
	UINode() {}
	~UINode();

	// populate local Properties from layout
	virtual void Load(const HNode& hNode) {}

	// populate mControls[]
	virtual void CreateControls(UIFactory* uiFactory) {}

	// called from worker thread, update local properties (TODO: refreshable?)
	virtual void Worker_Refresh() {}

	// called from ui, populate a message which will later be serviced on worker
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) {}

	// called from worker thread
	virtual void Worker_Message(const UINodeMessage& Message) {}

	// called on main thread from tick: copy any updated property data to mControls[]
	virtual void Main_Update() {}

	std::vector<UIControl*> mControls;
};

UINode* CreateUINode(const HNode& hNode);
