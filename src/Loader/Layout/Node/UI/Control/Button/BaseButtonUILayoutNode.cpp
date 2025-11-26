#include "Loader/Layout/Node/UI/Control/Button/BaseButtonUILayoutNode.h"

void BaseButtonUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mButton = CreateButton(uiFactory);
	ResizeButton();

	#ifdef USE_BINDING
	PropertyBinding::Bind(this, &mText,    mButton, &mButton->mLabel,   false);
	#endif
}
