#include "Loader/Layout/Node/Container/GridContainerLayoutNode.h"

void GridContainerLayoutNode::Static_LayoutLoad(const HNode* hNode, GridContainerLayoutNode* lNode, const LayoutNodeInitData& init)
{
	int columnIndex = 0;
	for(const HNode* hNodeColumn : hNode->mChildren)
	{
		assert(hNodeColumn->mName == "col");
		for(const HNode* hNodeCell : hNodeColumn->mChildren)
		{
			LayoutNode* lChildNode = nullptr;

			if (Static_CreateChild(hNodeCell, lNode, init, true, &lChildNode))
				;
			else
				LayoutLoad_Fail(hNodeCell);

			if (lChildNode)
				lNode->mChildToColumn.emplace(lChildNode, columnIndex);
		}
		++columnIndex;
	}
}

UIControl* GridContainerLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateGridContainer();
}

UIContainer::Setup* GridContainerLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIGridContainer::Setup;
}

// at time of writing the only valid child is a DeviceLayoutNode
void GridContainerLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	int colIdx = mChildToColumn[childNode];
	containerSetup->AddChild(childRoot, colIdx);
}

void GridContainerLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	UIGridContainer* container = (UIGridContainer*)rootControl;

	uiMain->ContainerApply(*container, *containerSetup);
}
