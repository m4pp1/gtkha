#include "Layout/Node/Container/StackContainerLayoutNode.h"

StackContainerLayoutNode* StackContainerLayoutNode::gThis = nullptr;

void StackContainerLayoutNode::Static_LayoutLoad(const HNode* hNode, StackContainerLayoutNode* lNode, const LayoutNodeInitData& init)
{
	lNode->mPageData.resize(hNode->mChildren.size());
	int childIndex = 0;
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		StackContainerLayoutNode::PageData& pageData = lNode->mPageData[childIndex++];
		if (hNodeChild->GetValue("pageName"))
		{
			pageData.mPageName = hNodeChild->GetValue("pageName");
			pageData.mPageIcon = hNodeChild->GetValue("pageIcon");
		}
		else
			assertm(false, "children of stack should have pageName");

		if (Static_CreateChild(hNodeChild, lNode, init, false, nullptr))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

StackContainerLayoutNode::StackContainerLayoutNode()
	: ContainerLayoutNode()
{
	mPackingForParent.mFill = true;

	// assume there is only one stack (specifically: the last one responds to bangs)
	// if we actually need to handle more than one, we can use names
	gThis = this;

	Exec::RegisterBang("stack_setpage", Bang_SetPage);
}

StackContainerLayoutNode::~StackContainerLayoutNode()
{
	gThis = nullptr;
}

bool StackContainerLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	hNode->GetBool("snap", mSnapTransition);

	return true;
}

// provide root control with a callback
// - this could have been accomplished by deriving UIControl instead, 
//   but containers behave quite differently to UIControls
//   particularly for this setup
UIControl* StackContainerLayoutNode::CreateRootControl(UIMain* uiMain)
{
	// arguably this could be achieved with by creating a helper object on the stack
	UIFactory::CallbackData callbackData;
	callbackData.mCallbackFunction = Static_Control_Callback;
	callbackData.mCallbackParam = this;
	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->PushCallbackData(callbackData);

	UIStackContainer* container = uiMain->GetFactory()->CreateStackContainer(nullptr, mSnapTransition);

	uiFactory->PopCallbackData();

	return container;
}

UIContainer::Setup* StackContainerLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	UIStackContainer::Setup* setup = new UIStackContainer::Setup;

	for(const PageData& pageData : mPageData)
		setup->AddPage(pageData.mPageName, pageData.mPageIcon);

	return setup;
}

void StackContainerLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIStackContainer::Setup* containerSetup = (UIStackContainer::Setup*)setup;

	// we don't have a child *index* and the child date is stored in a vector, not a map
	// so just search to find the page index of the given child
	size_t searchIndex = 0;
	for(LayoutNode* searchChild : mChildNodes)
	{
		if (searchChild == childNode)
		{
			PageData& pageData = mPageData[searchIndex];
			pageData.mLayoutNode = childNode; // cache this to minimize places we assume 1:1 mChildNodes:mPageData relationship

			childRoot->mDebugName = pageData.mPageName; // overwrite yaml node name with page name
			//printf("%p stomping name %s\n", childRoot->mImpl, childRoot->mDebugName.c_str());

			containerSetup->AddChild(childRoot, searchIndex);
			return;
		}
		++searchIndex;
	}

	assert(false); // failed to find childNode
}

void StackContainerLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIStackContainer::Setup* containerSetup = (UIStackContainer::Setup*)setup;
	UIStackContainer* container = (UIStackContainer*)rootControl;

	uiMain->ContainerApply(*container, *containerSetup);
}

void StackContainerLayoutNode::Static_Control_Callback(void* param, UIControl* control)
{
	// something needs to update the state, this is basic convention of CopyNativeToUIControl()
	UIMain::TControlArray controls = { control };
	gUIMain->CopyNativeToUIControl(controls);

	// as we don't have any hefty payload, there's no point involving messaging, we'll process directly:
	StackContainerLayoutNode* uiNode = (StackContainerLayoutNode*)param;
	uiNode->ProcessEvent(control);

	// as our ProcessEvent() is so minimal, no need for CopyUIControlToNative()
}

void StackContainerLayoutNode::ProcessEvent(UIControl* control)
{
	// we only have a single control, so don't bother storing UIStackContainer in a member and comparing.
	// messages don't contain any state, the UIControls just update their own state and call this callback,
	// then we update ours either through binding, or a simple member copy like this.
	UIStackContainer* container = (UIStackContainer*)control;
	mSelection = container->mSelection.Get();

	printf("StackContainerLayoutNode::ProcessEvent() selection %d -> %d\n", mOldSelection, mSelection);

	if (mSelection != mOldSelection)
	{
		LayoutNode* oldChild = (mOldSelection != -1) ? mChildNodes[mOldSelection] : nullptr;
		LayoutNode* newChild = (   mSelection != -1) ? mChildNodes[   mSelection] : nullptr;
		for(PageChangedCallback* callback : mPageChangedCallbacks)
			callback->OnPageChanged(oldChild, newChild);
	}

	mOldSelection = mSelection;
}

// external mechanism for setting active page
void StackContainerLayoutNode::SetPage(const char* args)
{
	UIStackContainer* stackControl = (UIStackContainer*)gThis->mControls[0];

	int pageIndex = -1;
	for(int i = 0; i < gThis->mPageData.size(); ++i)
		if (mPageData[i].mPageName == args)
			pageIndex = i;

	if (pageIndex != -1)
		gUIMain->StackSetPageIndex(*stackControl, pageIndex); // indirectly updates UIStackContainer::mSelection via callback
	else
		printf("StackContainerLayoutNode::SetPage(%s): unknown page\n", args);
}

void StackContainerLayoutNode::SetPageContainingLayoutNode(LayoutNode* searchNode)
{
	for(const PageData& pageData : mPageData)
	{
		if (pageData.mLayoutNode->ContainsChild(searchNode))
		{
			SetPage(pageData.mPageName.c_str());
			return;
		}
	}

	assert(false);
}
