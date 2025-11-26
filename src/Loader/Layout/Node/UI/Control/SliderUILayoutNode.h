#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"

// this is the one 'control' UILayoutNode which actually creates multiple controls in InternalCreateControls(),
// so actually warrants the root control container. 
// tbh the fact that it does this is a little weird, 
// but it is at least convenient in its current placement alongside the gridded device controls.

class SliderUILayoutNode : public UILayoutNode
{
public:
	const bool SlidersNoisy = false;

	// static
	static const char* Static_GetNodeName() { return "slider"; }

	// Reflectable
	virtual THash GetType() const override { return 'LSLI'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "label",   &mText,   PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		_Add(data, "value",   &mValue,  PropertyDef::Flag_ConfigIgnore   );
		_Add(data, "getCmd",  &mGetCmd, PropertyDef::Flag_ConfigMandatory);
		_Add(data, "setCmd",  &mSetCmd, PropertyDef::Flag_ConfigMandatory);
	}

	// UILLayoutNode
	SliderUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void Worker_InternalRefresh() override;
	virtual bool Worker_Message(const UINodeMessage& message) override;

private:
	// properties
	FixedStringPropertyData mText;
	FloatPropertyData       mValue = FloatPropertyData(0.0f);
	FixedStringPropertyData mGetCmd;
	FixedStringPropertyData mSetCmd;

	// controls
	UILabel*  mLabel;
	UISlider* mSlider;
};
