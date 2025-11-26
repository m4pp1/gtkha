#include "Loader/Layout/Node/UI/Compound/LabelSliderUILayoutNode.h"

LabelSliderUILayoutNode::LabelSliderUILayoutNode()
	: SliderUILayoutNode()
{
	// our caller checks mIsDynamic, so we need to set it here (or ctor)
	mIsDynamic = true;
}

void LabelSliderUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mLabel  = uiFactory->CreateLabel();
	mLabel->mSizeX = ButtonWidth; // when we have a grid with BasicDeviceUI (button+slider) we'd like this node to look consistent

	SliderUILayoutNode::InternalCreateControls(uiFactory);
	
	#ifdef USE_BINDING
	PropertyBinding::Bind(this, &mText,  mLabel,  &mLabel->mLabel,  false);
	#endif
}
