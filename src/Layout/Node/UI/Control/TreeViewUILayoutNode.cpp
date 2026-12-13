#include "Layout/Node/UI/Control/TreeViewUILayoutNode.h"

TreeViewUILayoutNode::TreeViewUILayoutNode()
	: UILayoutNode()
{
}

void TreeViewUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mTreeView = uiFactory->CreateTreeView();
	mTreeView->mParentFill = true;
}
