#include "Loader/Layout/Node/Container/StackLayoutNode.h"
#include "Loader/Layout/Node/Container/GridLayoutNode.h"
#include "Loader/Layout/Node/Container/LinearLayoutNode.h"

StackLayoutNode* StackLayoutNode::gThis = nullptr;

void StackLayoutNode::Static_LayoutLoad(const HNode* hNode, StackLayoutNode* lNode, const LayoutNodeInitData& init)
{
	lNode->mPageData.resize(hNode->mChildren.size());
	int childIndex = 0;
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		StackLayoutNode::PageData& pageData = lNode->mPageData[childIndex++];
		if (hNodeChild->GetValue("pageName"))
		{
			pageData.mPageName = hNodeChild->GetValue("pageName");
			pageData.mPageIcon = hNodeChild->GetValue("pageIcon");
		}
		else
			assertm(false, "children of stack should have pageName");

		if (hNodeChild->mName == "grid")
			GridLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LinearLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

StackLayoutNode::StackLayoutNode()
	: LayoutNode()
{
	mPackingForParent.mFill = true;

	// assume there is only one stack (specifically: the last one responds to bangs)
	// if we actually need to handle more than one, we can use names
	gThis = this;

	Exec::RegisterBang("stack_setpage", Bang_SetPage);
}

StackLayoutNode::~StackLayoutNode()
{
	gThis = nullptr;
}

UIControl* StackLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateStackContainer();
}

UIContainer::Setup* StackLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	UIStackContainer::Setup* setup = new UIStackContainer::Setup;

	for(const PageData& pageData : mPageData)
		setup->AddPage(pageData.mPageName, pageData.mPageIcon);

	return setup;
}

void StackLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIStackContainer::Setup* containerSetup = (UIStackContainer::Setup*)setup;

	// we don't have a child *index* and the child date is stored in a vector, not a map
	// so just search to find the page index of the given child
	size_t searchIndex = 0;
	for(LayoutNode* searchChild : mChildNodes)
	{
		if (searchChild == childNode)
		{
			childRoot->mDebugName = mPageData[searchIndex].mPageName; // overwrite yaml node name with page name
			//printf("%p stomping name %s\n", childRoot->mImpl, childRoot->mDebugName.c_str());

			containerSetup->AddChild(childRoot, searchIndex);
			return;
		}
		++searchIndex;
	}

	assert(false); // failed to find childNode
}

void StackLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIStackContainer::Setup* containerSetup = (UIStackContainer::Setup*)setup;
	UIStackContainer* container = (UIStackContainer*)rootControl;

	uiMain->ContainerApply(*container, *containerSetup);
}

void StackLayoutNode::SetPage(const char* args)
{
	UIStackContainer* stackControl = (UIStackContainer*)gThis->mControls[0];

	int pageIndex = -1;
	for(int i = 0; i < gThis->mPageData.size(); ++i)
		if (mPageData[i].mPageName == args)
			pageIndex = i;

	if (pageIndex != -1)
		gUIMain->StackSetPageIndex(*stackControl, pageIndex);
	else
		printf("StackLayoutNode::SetPage(%s): unknown page\n", args);
}
