/*
 * Original goal was just to make it quick to add pages and components to those pages.
 * Now aiming at more control over layout on individual pages and to generally 
 * improve the loading process (e.g. so gutter and pager require less custom flow).
 * 
 * The outer levels of the layout tend to contain grouping, while the inner parts
 * describe 'Device's to create, which merely consume their child data as inputs
 * rather than being literal control definitions we get in the outer parts.
 */

#include "Loader/Layout/Layout.h"
#include "Loader/Layout/Node/Container/StackLayoutNode.h"
#include "Loader/Layout/Node/Container/GridLayoutNode.h"
#include "Loader/Layout/Node/Container/LinearLayoutNode.h"
#include "Loader/Layout/Node/Misc/SeparatorLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Loader/Main.h"

#include "UI/UIMain.h"

void Layout_UIInit(UIMain* uiMain)
{
	UILayoutNode::Static_SetUIMain(uiMain);
}

//
// LayoutLoad: create LayoutNodes from HNodes. recursively calls functions to simulate a schema
//

LayoutNode* gRoot;

void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init)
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

//
// Populate LayoutNodes (with gtk widgets etc)
//

UIControl* Layout_Populate(UIMain* uiMain)
{
	return gRoot->VisitNodeAndCreateRoot(uiMain, true);
}


void Layout_Free()
{
	delete gRoot;
}
