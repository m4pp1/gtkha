#include "Layout/Node/LayoutNode.h"
#include "Refresh/Refresh.h"
#include "Util/Log.h"

UIMain* LayoutNode::gUIMain;

void LayoutNode::Static_SetUIMain(UIMain* uiMain)
{
	gUIMain = uiMain;
}

LayoutNode::LayoutNode()
	: mUpdateFrequency(RefreshHandler::DefaultUpdateFrequency)
{
}

bool LayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	assert(hNode);	
	mName = hNode->mName;
	
	// for debugging
	mID = hNode->mID;
	if (const char* debug = hNode->GetValue("debugid"))
		mID = debug;

	if (const char* alias = hNode->GetValue("alias"))
		mAlias = alias;

	// initial crude packing information
	// - existing yaml spec is that a node specifies packing for its parent
	// - this previously only worked on LinearContainerLayoutNode
	// - roll it out so all nodes can have a 'fill'
	// - while it seems a bit confusing for the child of a Linear to have the packing struct of the Linear
	//   it is at least logical
	// - however, this seriously restricts our ability to represent packing information in a child
	//   because (at time of writing) the HNode is no longer available by the point we're applying packing
	//   so for now just keep it very simple: a flag
	hNode->GetBool("fillparent", mPackingForParent.mFill);

	if (const char* value = hNode->GetValue("frequency"))
		mUpdateFrequency = atof(value);

	return true;
}

LayoutNode::~LayoutNode()
{
	for(UIControl* control : mControls)
		delete control;

	for (LayoutNode* child : mChildNodes)
		delete child;
}

UIControl* LayoutNode::VisitNodeAndCreateRoot(UIMain* uiMain, bool isRoot)
{
	// create this nodes root
	// - it may be the only UIControl we have
	// - or it may be a UIContainer for the other controls
	UIControl* rootControl = CreateRootControl(uiMain);
	rootControl->mDebugName = mName;
	mControls.push_back(rootControl);
	//printf("%p setting name %s\n", rootControl->mImpl, mName.c_str());

	// use the legacy function to create the supplemental controls
	// they add to mControls[], as before
	std::vector<UIControl*> supplementalControls;
	CreateControls(uiMain, supplementalControls); // note: this also has a return value

	// now we need to recurse to child nodes
	Container_CreateNodes(rootControl, supplementalControls);

	return rootControl;
}

void LayoutNode::RecursivePostAttach()
{
	PostAttach();

	for (LayoutNode* child : mChildNodes)
		child->RecursivePostAttach();
}

LayoutNode* LayoutNode::FindChildByAlias(const std::string& alias)
{
	if (mAlias == alias)
		return this;

	for(LayoutNode* child : mChildNodes)
		if (LayoutNode* ret = child->FindChildByAlias(alias))
			return ret;

	return nullptr;
}

bool LayoutNode::ContainsChild(LayoutNode* searchChild) const
{
	if (this == searchChild)
		return true;

	for(LayoutNode* iterChild : mChildNodes)
		if (iterChild->ContainsChild(searchChild))
			return true;

	return false;
}

std::string LayoutNode::Worker_DescribeRefreshable() const
{
	return mID + std::string("-LN:") + FourCC(Layout_GetType());
}

//
//
//

void LayoutLoad_Fail(const HNode* hNode)
{
	#if 0
	assertm(false, "unrecognised node type %s at %s\n", hNode->mName.c_str(), hNode->GetID());
	#else
	warn("unrecognised node type %s at %s\n", hNode->mName.c_str(), hNode->GetID());
	#endif
}
