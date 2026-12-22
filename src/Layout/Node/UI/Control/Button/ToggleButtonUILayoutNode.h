// button with a pressed state which is fetched during refresh with 'check'
// and triggers enable/disable command when manually pressed/unpressed

#pragma once
#include "Layout/Node/UI/Control/Button/BaseButtonUILayoutNode.h"
#include "Util/Exec.h"

class ToggleButtonUILayoutNode : public BaseButtonUILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "toggle"; }

	// Reflectable
	virtual THash GetType() const override { return 'LTOG'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		BaseButtonUILayoutNode::Reflect(data);

		_Add(data, "pressed",    &mPressed,    PropertyDef::Flag_ConfigIgnore);
		_Add(data, "checkCmd",   &mCheckCmd,   PropertyDef::Flag_ConfigMandatory);
		_Add(data, "pressedCmd", &mPressedCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "releasedCmd",&mReleasedCmd, PropertyDef::Flag_ConfigMandatory);
	}

	// UILLayoutNode
	ToggleButtonUILayoutNode();
	~ToggleButtonUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void Worker_InternalRefresh() override;
	virtual bool Worker_Message(const UINodeMessage& message) override;

	// BaseButtonUILayoutNode
	virtual UIButton* CreateButton(UIFactory* uiFactory) override;

	static int Bang_ButtonIsPressed(const char* args, Exec::TStringArray* outStrings);
	static std::vector<ToggleButtonUILayoutNode*> gToggles;

protected:
	// properties
	BoolPropertyData        mPressed = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mPressedCmd;
	FixedStringPropertyData mReleasedCmd;
};
