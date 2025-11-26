#pragma once
#include "Loader/Layout/Node/UI/Control/SliderUILayoutNode.h"

// composite class extending slider to add a label
// this exists to keep things consistent in the grid with BasicDeviceUI nodes

class LabelSliderUILayoutNode : public SliderUILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "labelslider"; }

	// Reflectable
	virtual THash GetType() const override { return 'LLSL'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		SliderUILayoutNode::Reflect(data);

		_Add(data, "label",   &mText,   PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
	}

	// UILLayoutNode
	LabelSliderUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;

private:
	// properties
	FixedStringPropertyData mText;

	// controls
	UILabel*  mLabel;
};
