#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"

//
// base class
//

class BaseButtonUILayoutNode : public UILayoutNode
{
public:
	// Reflectable
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "label", &mText,  PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		_Add(data, "sizex", &mSizeX);
		_Add(data, "sizey", &mSizeY);
		_Add(data, "autosize", &mAutoSize);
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
		bool stompSize = mAutoSize.Get();
		if (stompSize)
		{
			mPackingForParent.mFill = true; // root control fills parent
			mButton->mParentFill = true; // button fills root control
		}
		// TODO: #copyassigned used to handle this, the quirk is we need to know where to copy it
		if (mSizeX.Get() != UIControl::Auto || stompSize) mButton->mSizeX = mSizeX.Get();
		if (mSizeY.Get() != UIControl::Auto || stompSize) mButton->mSizeY = mSizeY.Get();
	}

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;

	virtual UIButton* CreateButton(UIFactory* uiFactory) = 0;

protected:
	// properties
	FixedStringPropertyData mText;
	IntPropertyData         mSizeX = IntPropertyData(-1); // previously declared in (base) Device, but only used by Button/Toggle
	IntPropertyData         mSizeY = IntPropertyData(-1); // so just move them here to avoid clutter. can move later if required.
	BoolPropertyData        mAutoSize = BoolPropertyData(false); // if set we will stomp the default UIControl values and force mSizeX/mSizeY

	// controls
	UIButton* mButton;
};

//
// button which doesn't have a pressed *state*, just performs an action when clicked
// see #enabled-confusion below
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

//
// button with a pressed state (see #enabled-confusion) which is fetched during refresh with 'check'
// and triggers enable/disable command when manually pressed/unpressed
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

	// BaseButtonUILayoutNode
	virtual UIButton* CreateButton(UIFactory* uiFactory) override;

protected:
	// properties
	BoolPropertyData        mEnabled = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mEnableCmd;
	FixedStringPropertyData mDisableCmd;
};

//
// button which is functionally equivalent to toggle, but is grouped
//

class RadioButtonUILayoutNode : public ToggleButtonUILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "radio"; }

	// Reflectable
	virtual THash GetType() const override { return 'LRAD'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		ToggleButtonUILayoutNode::Reflect(data);

		// unselecting has no meaning, so we'll unconditionally ignore it
		PropertyDef* disableDef = data.Find("disableCmd");
		disableDef->mFlags &= ~PropertyDef::Flag_ConfigMandatory;

		_Add(data, "filter", &mFilter, PropertyDef::Flag_ConfigMandatory);
		_Add(data, "else", &mElse);
	}
	virtual bool DynamicIsMandatoryPropertyStillMandatory(const PropertyDef& def) const
	{
		if (def.mName == "filter")
		{
			// radios need a filter, unless they are an else
			if (mInRadioGroup && mElse.Get())
				return false;
		}
		else if (def.mName == "checkCmd")
		{
			// radios and elses do not require a checkCmd
			if (mInRadioGroup || mElse.Get())
				return false;
		}

		return true;
	}

	// UILLayoutNode
	RadioButtonUILayoutNode();
	bool Load(const HNode* hNode, const LayoutNodeInitData& init);

	static constexpr int Layout_NodeType = 'RADI';
	virtual int Layout_GetType() const { return Layout_NodeType; }	

protected:
	virtual bool Worker_Message(const UINodeMessage& message) override;
	virtual void Worker_InternalRefresh() override;

	// BaseButtonUILayoutNode
	UIButton* CreateButton(UIFactory* uiFactory) override;

protected:
	friend class RadioGroupLinearContainerLayoutNode;

	// properties
	FixedStringPropertyData mFilter;
	BoolPropertyData mElse;

private:
	bool mInRadioGroup = false;
};
