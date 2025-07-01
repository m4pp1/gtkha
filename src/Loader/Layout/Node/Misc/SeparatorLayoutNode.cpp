#include "Loader/Layout/Node/Misc/SeparatorLayoutNode.h"

void SeparatorLayoutNode::Static_LayoutLoad(const HNode* hNode, SeparatorLayoutNode* lNode, const LayoutNodeInitData& init)
{
}

bool SeparatorLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	const char* value = hNode->GetValue("orient");
	bool ok = OrientationFromString(value, mOrient);
	assertm(ok, "%s: orientation not specified for invalid\n", value);

	return ok;
}

UIControl* SeparatorLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateSeparator(mOrient);
}
