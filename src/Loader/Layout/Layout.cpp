#include "Loader/Layout/Layout.h"
#include "Loader/Layout/Node/Container/ContainerLayoutNode.h"
#include "Loader/Main.h"

#include "UI/UIMain.h"

LayoutNode* gRoot;

void Layout_UIInit(UIMain* uiMain)
{
	LayoutNode::Static_SetUIMain(uiMain);
}

void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNodeInitData& init)
{
	gRoot = lNode;

	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (ContainerLayoutNode::Static_CreateChild(hNodeChild, lNode, init, false, nullptr))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

UIControl* Layout_Populate(UIMain* uiMain)
{
	return gRoot->VisitNodeAndCreateRoot(uiMain, true);
}

void Layout_PostAttach()
{
	gRoot->RecursivePostAttach();
}

LayoutNode* Layout_Search(const std::string& alias)
{
	return gRoot->FindChildByAlias(alias);
}

void Layout_Tick()
{
}

void Layout_Free()
{
	delete gRoot;
	gRoot = nullptr;
}
