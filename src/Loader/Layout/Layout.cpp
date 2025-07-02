#include "Loader/Layout/Layout.h"
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Loader/Layout/Node/Container/StackLayoutNode.h"
#include "Loader/Layout/Node/Container/GridLayoutNode.h"
#include "Loader/Layout/Node/Container/LinearLayoutNode.h"
#include "Loader/Layout/Node/Misc/SeparatorLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Loader/Main.h"

#include "UI/UIMain.h"

LayoutNode* gRoot;

void Layout_UIInit(UIMain* uiMain)
{
	UILayoutNode::Static_SetUIMain(uiMain);
}

void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNodeInitData& init)
{
	gRoot = lNode;

	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "stack")
			StackLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<StackLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "grid")
			GridLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LinearLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "separator")
			SeparatorLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<SeparatorLayoutNode>(hNodeChild, init), init);
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

UIControl* Layout_Populate(UIMain* uiMain)
{
	return gRoot->VisitNodeAndCreateRoot(uiMain, true);
}

void Layout_Tick()
{
	DeviceLayoutNode::Static_SyncUpdate();
	UILayoutNode::Static_Tick();
}

void Layout_Free()
{
	delete gRoot;
	gRoot = nullptr;
}
