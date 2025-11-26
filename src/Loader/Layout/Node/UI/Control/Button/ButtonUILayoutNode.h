#pragma once
#include "Loader/Layout/Node/UI/Control/Button/BaseButtonUILayoutNode.h"

//
// button which doesn't have a pressed *state*, just performs an action when clicked
// see #enabled-confusion below
//

class ButtonUILayoutNode : public BaseButtonUILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "button"; }

	// Reflectable
	virtual THash GetType() const override { return 'LBUT'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BaseButtonUILayoutNode::Reflect(data);

		_Add(data, "clickCmd",    &mClickCmd,    PropertyDef::Flag_ConfigMandatory);
		_Add(data, "enabled",     &mEnabled,     PropertyDef::Flag_ConfigIgnore);
		_Add(data, "isEnabledCmd",&mIsEnabledCmd,0);
	}

	// UILLayoutNode
	ButtonUILayoutNode();
	bool Load(const HNode* hNode, const LayoutNodeInitData& init);

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual bool Worker_Message(const UINodeMessage& message) override;
	virtual void Worker_InternalRefresh() override;

	// BaseButtonUILayoutNode
	virtual UIButton* CreateButton(UIFactory* uiFactory) override;

private:
	// properties
	BoolPropertyData        mEnabled = BoolPropertyData(true); // #enabled-confusion: enabled literally means the button is enabled
	FixedStringPropertyData mClickCmd;
	FixedStringPropertyData mIsEnabledCmd;

	//
	bool mTemp = false;
};

