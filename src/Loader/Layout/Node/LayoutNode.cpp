#include "Loader/Layout/Node/LayoutNode.h"
#include "Loader/Layout/Node/Container/GridLayoutNode.h" // TODO: we can remove these, eg. add LayoutNode::IsContainer()
#include "Loader/Layout/Node/Container/StackLayoutNode.h"
#include "Loader/Layout/Node/Container/LinearLayoutNode.h"
#include "Loader/Layout/Node/Container/FrameLayoutNode.h"
#include "Device/Refresh.h"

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
	mID = hNode->mID; // for debugging
	if (const char* alias = hNode->GetValue("alias"))
		mAlias = alias;

	// initial crude packing information
	// - existing yaml spec is that a node specifies packing for its parent
	// - this previously only worked on LinearLayoutNode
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
	if (UIContainer::Setup* setup = Container_CreateSetup(uiMain))
	{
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

			switch(childNode->Layout_GetType())
			{
			case StackLayoutNode::Layout_NodeType:
			case GridLayoutNode::Layout_NodeType:
			case LinearLayoutNode::Layout_NodeType:
			case FrameLayoutNode::Layout_NodeType:
				//printf("%p applying name %s\n", childRoot->mImpl, childRoot->mDebugName.c_str());
				uiMain->ApplyLayout(childNode->mControls);
				break;
			}
		}
		#endif
	}

	// i'm not super sure this is the right order, but i think it's roughly consistent with what went before
	PostAttach();

	return rootControl;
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
	return std::string("LN:") + FourCC(Layout_GetType());
}

//
//
//

void LayoutLoad_Fail(const HNode* hNode)
{
	#if 0
	assertm(false, "unrecognised node type %s at %s\n", hNode->mName.c_str(), hNode->GetID());
	#else
	printf("unrecognised node type %s at %s\n", hNode->mName.c_str(), hNode->GetID());
	#endif
}
