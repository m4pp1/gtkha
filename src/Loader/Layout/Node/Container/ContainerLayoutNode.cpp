#include "Loader/Layout/Node/Container/ContainerLayoutNode.h"
// Container types
#include "Loader/Layout/Node/Container/StackContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/ScrollableContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/LinearContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/GridContainerLayoutNode.h"
#include "Loader/Layout/Node/Container/FrameContainerLayoutNode.h"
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
