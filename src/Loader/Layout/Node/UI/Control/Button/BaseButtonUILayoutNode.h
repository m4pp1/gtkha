// base button class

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
