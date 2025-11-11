#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"

class ContainerLayoutNode : public LayoutNode
{
public:
	ContainerLayoutNode() : LayoutNode() {}

	static bool Static_CreateChild(const HNode* hNodeChild, LayoutNode* lNode, const LayoutNodeInitData& init, bool supportControls, LayoutNode** outControl);

protected:
	virtual bool Container_Is() override { return true; }
	virtual void Container_CreateNodes(UIControl* rootControl, std::vector<UIControl*>& supplementalControls) override;

	// full container interface
	// - containers are a bit fiddly to setup currently, as there aren't concrete types we can easily create on the stack
	//   so we instead add these virtuals to handle this
	// - i've made these methods pure virtual just as a reminder to implement them for container classes,
	//   they aren't strictly mandatory (as the commented out code hopefully makes clear)
	virtual UIContainer::Setup* Container_CreateSetup(UIMain* uiMain) =0; // { return nullptr; }
	virtual void Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) = 0; // {}
	virtual void Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup) = 0; // {}
};
