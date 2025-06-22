#include "Loader/Layout/Node/Container/GridLayoutNode.h"
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"

void GridLayoutNode::Static_LayoutLoad(const HNode* hNode, GridLayoutNode* lNode, const LayoutNode::InitData& init)
{
	int columnIndex = 0;
	for(const HNode* hNodeColumn : hNode->mChildren)
	{
		assert(hNodeColumn->mName == "col");
		for(const HNode* hNodeCell : hNodeColumn->mChildren)
		{
			//assert(hNodeColumn->mName == "whatever device uses"); << it's too varied to know
			DeviceLayoutNode* deviceLayoutNode = lNode->CreateChild<DeviceLayoutNode>(hNodeCell, init);
			DeviceLayoutNode::Static_LayoutLoad(hNodeCell, deviceLayoutNode, init);
			lNode->mChildToColumn.emplace(deviceLayoutNode, columnIndex);
		}
		++columnIndex;
	}
}

GridLayoutNode::GridLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
}

UIControl* GridLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateGridContainer();
}

UIContainer::Setup* GridLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIGridContainer::Setup;
}

// at time of writing the only valid child is a DeviceLayoutNode
void GridLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	int colIdx = mChildToColumn[childNode];
	containerSetup->AddChild(childRoot, colIdx);
}

void GridLayoutNode::Container_AttachChildNodes(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	UIGridContainer* container = (UIGridContainer*)rootControl;

	uiMain->GetFactory()->ContainerApply(*container, *containerSetup);
}
