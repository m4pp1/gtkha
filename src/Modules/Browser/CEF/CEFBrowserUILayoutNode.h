#pragma once
#include "common.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

// ideally we'd just have created a FrameContainerLayoutNode, but that's just a LayoutNode - not a UILayoutNode.
// it's redundant to have wrap a Frame in a LinearLayout, but it's a simpler route
class CEFBrowserUILayoutNode : public UILayoutNode
{
public:
	// we don't need Static_GetNodeName(), as we are created explicitly

	// Reflectable
	virtual THash GetType() const override { return 'CBRO'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		// i'm not going to bother with properties, which is sadly inconsistent with the GTK impl
	}

	CEFBrowserUILayoutNode()
		: UILayoutNode()
	{
	}

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		UIFrameContainer::Setup setup;
		mFrame = uiFactory->CreateFrameContainer(&setup);
		mFrame->mLabel.Set("Click a link to load browser");

		mPackingForParent.mFill = true;
		mFrame->mParentFill = true;
	}

private:
	UIFrameContainer* mFrame;
};
