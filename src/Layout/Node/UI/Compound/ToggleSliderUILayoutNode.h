// per LabelSlider, but with a Toggle instead
// lots of clunky copy/paste from ToggleButtonUILayoutNode

#pragma once
#include "Layout/Node/UI/Control/SliderUILayoutNode.h"

class ToggleSliderUILayoutNode : public SliderUILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "toggleslider"; }

	// Reflectable
	virtual THash GetType() const override { return 'TLSL'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		SliderUILayoutNode::Reflect(data);

		_Add(data, "label",   &mText,   PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label

		// from ToggleButtonUILayoutNode
		_Add(data, "pressed",    &mPressed,    PropertyDef::Flag_ConfigIgnore);
		_Add(data, "checkCmd",   &mCheckCmd,   PropertyDef::Flag_ConfigMandatory);
		_Add(data, "pressedCmd", &mPressedCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "releasedCmd",&mReleasedCmd, PropertyDef::Flag_ConfigMandatory);
	}

	// UILLayoutNode
	ToggleSliderUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void Worker_InternalRefresh() override;
	virtual bool Worker_Message(const UINodeMessage& message) override;

private:
	// properties
	FixedStringPropertyData mText;
	// from ToggleButtonUILayoutNode
	BoolPropertyData        mPressed = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mPressedCmd;
	FixedStringPropertyData mReleasedCmd;

	// controls
	UIToggleButton* mToggle;
};
