#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"

class BaseButtonUILayoutNode : public UILayoutNode
{
public:
	// Reflectable
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "label", &mText,  PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		_Add(data, "sizex", &mSizeX);
		_Add(data, "sizey", &mSizeY);
	}

	// UINode
	BaseButtonUILayoutNode()
		: UILayoutNode()
	{
	}

	#ifdef USE_BINDING
	#else
	virtual void ManuallyCopyNonPropertyDataToUIControls() override
	{
		mButton->mLabel.Set(mText.Get());

		UINode::ManuallyCopyNonPropertyDataToUIControls();
	}
	#endif

	void ResizeButton()
	{
		// TODO: #copyassigned used to handle this, the quirk is we need to know where to copy it
		if (mSizeX.Get() != UIControl::Auto) mButton->mSizeX = mSizeX.Get();
		if (mSizeY.Get() != UIControl::Auto) mButton->mSizeY = mSizeY.Get();
	}

	// properties
	FixedStringPropertyData mText;
	IntPropertyData         mSizeX = IntPropertyData(-1); // previously declared in (base) Device, but only used by Button/Toggle
	IntPropertyData         mSizeY = IntPropertyData(-1); // so just move them here to avoid clutter. can move later if required.

	// controls
	UIButton* mButton;
};

//
//
//

class ButtonUILayoutNode : public BaseButtonUILayoutNode
{
public:
	static constexpr bool ButtonsNoisy = false;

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

private:
	// properties
	BoolPropertyData        mEnabled = BoolPropertyData(true); // #enabled-confusion: enabled literally means the button is enabled
	FixedStringPropertyData mClickCmd;
	FixedStringPropertyData mIsEnabledCmd;

	//
	bool mTemp = false;
};

//
//
//

class ToggleButtonUILayoutNode : public BaseButtonUILayoutNode
{
public:
	const bool TogglesNoisy = false;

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

private:
	// properties
	BoolPropertyData        mEnabled = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mEnableCmd;
	FixedStringPropertyData mDisableCmd;
};
