#include "Loader/Layout/Node/Container/ContainerLayoutNode.h"
// Container types
#include "Loader/Layout/Node/Container/StackContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/ScrollableContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/LinearContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/RadioGroupLinearContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/GridContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/FrameContainerLayoutNode.h"
// Separator is a rule unto itself ;P
#include "Loader/Layout/Node/Misc/SeparatorLayoutNode.h"
// Control types
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

bool ContainerLayoutNode::Static_CreateChild(const HNode* hNodeChild, LayoutNode* lNode, const LayoutNodeInitData& init, bool supportControls, LayoutNode** outControl)
{
	if (hNodeChild->mName == "stack")
		StackContainerLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<StackContainerLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "linear")
		LinearContainerLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearContainerLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "radiogroup")
		RadioGroupLinearContainerLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<RadioGroupLinearContainerLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "grid")
		GridContainerLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridContainerLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "frame")
		FrameContainerLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<FrameContainerLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "scrollable")
		ScrollableContainerLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<ScrollableContainerLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "separator")
		SeparatorLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<SeparatorLayoutNode>(hNodeChild, init), init);
	else if (supportControls)
	{
		LayoutNode* lChildNode = nullptr;

		if (UILayoutNode::Static_SupportsName(hNodeChild))
			lChildNode = UILayoutNode::Static_Create(hNodeChild, lNode, init);
		else if (lChildNode = lNode->CreateChild<DeviceLayoutNode>(hNodeChild, init))
			;
		else
			return false;

		if (outControl)
			*outControl = lChildNode;
	}
	else
		return false;

	return true;
}

void ContainerLayoutNode::Container_CreateNodes(UIControl* rootControl, std::vector<UIControl*>& supplementalControls)
{
	UIMain* uiMain = gUIMain;

	if (UIContainer::Setup* setup = Container_CreateSetup(uiMain))
	{
		// at time of writing no *containers* have CreateControls() impls which populate supplementalControls[], but i'm keeping the code for now
		for(UIControl* control : supplementalControls)
			Container_AddChild(uiMain, setup, nullptr, control); // we don't have a LayoutNode. at best we could pass 'this'

		for(LayoutNode* childNode : mChildNodes)
		{
			UIControl* childRoot = childNode->VisitNodeAndCreateRoot(uiMain, false);
			// this is a virtual function
			// - it takes childNode so we can read the packing (assuming LayoutNode can keep its HNode)
			// - it does <something> with childRoot, generally its going to build a Packing
			Container_AddChild(uiMain, setup, childNode, childRoot);
		}

		Container_Apply(uiMain, (UIContainer*)rootControl, setup);
		delete setup;

		// all the container fill logic has moved to GtkUI*Container::ContainerApply()
		// but that means nothing is calling GtkUIControl::ApplyLayout() on them

		#if 0
		printf("%p applying name %s\n", rootControl->mImpl, mName.c_str());
		uiMain->ApplyLayout(mControls);
		#else // we do miss some nodes this way, but it ensures that names overridden in Container_AddChild() are applied
		for(LayoutNode* childNode : mChildNodes)
		{
			UIControl* childRoot = childNode->mControls[0];

			if (childNode->Container_Is())
			{
				//printf("%p applying name %s\n", childRoot->mImpl, childRoot->mDebugName.c_str());
				uiMain->ApplyLayout(childNode->mControls);
				break;
			}
		}
		#endif
	}
}
