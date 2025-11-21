#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"

class LabelUILayoutNode : public UILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "label"; }

	// Reflectable
	virtual THash GetType() const override { return 'LLAB'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "text",   &mText,   PropertyDef::Flag_ConfigParseText);
		_Add(data, "getCmd", &mGetCmd, 0); // Labels used PropertyDef::Flag_ConfigMandatory, seems unncecessary
		_Add(data, "width",  &mWidth,  0);
		_Add(data, "useDefaultOnFail", &mUseDefaultOnFail, 0);
	}

	// UILayoutNode
	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void Worker_InternalRefresh() override;

	#ifdef USE_BINDING
	#else
	virtual void ManuallyCopyNonPropertyDataToUIControls() override
	{
		mLabel->mLabel.Set(mText.Get());

		UINode::ManuallyCopyNonPropertyDataToUIControls();
	}
	#endif

private:
	// properties
	FixedStringPropertyData mText;
	FixedStringPropertyData mGetCmd;
	IntPropertyData         mWidth  = IntPropertyData(UIControl::Auto);
	BoolPropertyData        mUseDefaultOnFail = false;

	// controls
	UILabel* mLabel;
	
	//
	std::string mDefault;
	EAlignment mAlign = EAlignment::Left;
};
