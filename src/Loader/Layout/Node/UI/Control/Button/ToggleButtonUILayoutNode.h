#pragma once
#include "Loader/Layout/Node/UI/Control/Button/BaseButtonUILayoutNode.h"

//
// button with a pressed state (see #enabled-confusion) which is fetched during refresh with 'check'
// and triggers enable/disable command when manually pressed/unpressed
//

class ToggleButtonUILayoutNode : public BaseButtonUILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "toggle"; }

	// Reflectable
	virtual THash GetType() const override { return 'LTOG'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BaseButtonUILayoutNode::Reflect(data);

		_Add(data, "enabled",    &mEnabled,    PropertyDef::Flag_ConfigIgnore); // #enabled-confusion: enabled means button is pressed >_<
		_Add(data, "checkCmd",   &mCheckCmd,   PropertyDef::Flag_ConfigMandatory);
		_Add(data, "enableCmd",  &mEnableCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "disableCmd", &mDisableCmd, PropertyDef::Flag_ConfigMandatory);
	}

	// UILLayoutNode
	ToggleButtonUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void Worker_InternalRefresh() override;
	virtual bool Worker_Message(const UINodeMessage& message) override;

	// BaseButtonUILayoutNode
	virtual UIButton* CreateButton(UIFactory* uiFactory) override;

protected:
	// properties
	BoolPropertyData        mEnabled = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mEnableCmd;
	FixedStringPropertyData mDisableCmd;
};
