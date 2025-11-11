#include "Loader/Layout/Node/Container/ContainerLayoutNode.h"
// Container types
#include "Loader/Layout/Node/Container/StackLayoutNode.h"
#include "Loader/Layout/Node/Container/ScrollableLayoutNode.h"
#include "Loader/Layout/Node/Container/LinearLayoutNode.h"
#include "Loader/Layout/Node/Container/GridLayoutNode.h"
#include "Loader/Layout/Node/Container/FrameLayoutNode.h"
#include "Loader/Layout/Node/Misc/SeparatorLayoutNode.h"
// Control types
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

bool ContainerLayoutNode::Static_CreateChild(const HNode* hNodeChild, LayoutNode* lNode, const LayoutNodeInitData& init, bool supportControls, LayoutNode** outControl)
{
	if (hNodeChild->mName == "stack")
		StackLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<StackLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "linear")
		LinearLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "grid")
		GridLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "frame")
		FrameLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<FrameLayoutNode>(hNodeChild, init), init);
	else if (hNodeChild->mName == "scrollable")
		ScrollableLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<ScrollableLayoutNode>(hNodeChild, init), init);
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
