#pragma once
#include "Layout/Node/UI/UILayoutNode.h"

class TreeViewUILayoutNode : public UILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "treeview"; }

	// Reflectable
	virtual THash GetType() const override { return 'LTRE'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
	}

	// UILLayoutNode
	TreeViewUILayoutNode();

	UITreeView* GetTreeViewControl() const { return mTreeView; }

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	//virtual void Worker_InternalRefresh() override;
	//virtual bool Worker_Message(const UINodeMessage& message) override;

private:
	UITreeView* mTreeView;
};
