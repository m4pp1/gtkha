#include "Loader/Layout/Node/Container/GridLayoutNode.h"
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

void GridLayoutNode::Static_LayoutLoad(const HNode* hNode, GridLayoutNode* lNode, const LayoutNodeInitData& init)
{
	int columnIndex = 0;
	for(const HNode* hNodeColumn : hNode->mChildren)
	{
		assert(hNodeColumn->mName == "col");
		for(const HNode* hNodeCell : hNodeColumn->mChildren)
		{
			LayoutNode* lChildNode = nullptr;

			if (Static_CreateChild(hNodeCell, lNode, init))
				;
			else if (UILayoutNode::Static_SupportsName(hNodeCell))
				lChildNode = UILayoutNode::Static_Create(hNodeCell, lNode, init);
			else if (lChildNode = lNode->CreateChild<DeviceLayoutNode>(hNodeCell, init))
				;
			else
				LayoutLoad_Fail(hNodeCell);

			if (lChildNode)
				lNode->mChildToColumn.emplace(lChildNode, columnIndex);
		}
		++columnIndex;
	}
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

void GridLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	UIGridContainer* container = (UIGridContainer*)rootControl;

	uiMain->ContainerApply(*container, *containerSetup);
}
