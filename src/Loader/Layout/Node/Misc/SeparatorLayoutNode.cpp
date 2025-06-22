#include "Loader/Layout/Node/Misc/SeparatorLayoutNode.h"

void SeparatorLayoutNode::Static_LayoutLoad(const HNode* hNode, SeparatorLayoutNode* lNode, const LayoutNode::InitData& init)
{
}

UIControl* SeparatorLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateSeparator(EOrientation::Vertical); // TODO: one day this will need to serialize (or have knowledge of its parent and infer)
}
