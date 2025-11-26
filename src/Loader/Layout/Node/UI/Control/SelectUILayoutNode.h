#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"

// if we want to restore this define, strictly we should implement a composite class per LabelSliderUILayoutNode
//#define SELECT_HAS_LABEL

class SelectUILayoutNode : public UILayoutNode
{
public:
	const bool SelectsNoisy = false;

	// static
	static const char* Static_GetNodeName() { return "select"; }

	// Reflectable
	virtual THash GetType() const override { return 'LSEL'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		#ifdef SELECT_HAS_LABEL
		_Add(data, "label",    &mText,     PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		#endif
		_Add(data, "selected", &mSelected, PropertyDef::Flag_ConfigIgnore);
		_Add(data, "enumCmd",  &mEnumCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "setCmd",   &mSetCmd,   PropertyDef::Flag_ConfigMandatory);
	}

	// UILLayoutNode
	SelectUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void ManuallyCopyNonPropertyDataToUIControls() override;
	virtual void Worker_InternalRefresh() override;
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override;
	virtual bool Worker_Message(const UINodeMessage& message) override;

private:
	// properties
	#ifdef SELECT_HAS_LABEL
	FixedStringPropertyData mText;
	#endif
	IntPropertyData         mSelected = IntPropertyData(-1); // TODO: presumably things like this don't need to be properties any more (unless we're able to bind them to the UIControl property)
	FixedStringPropertyData mEnumCmd;
	FixedStringPropertyData mSetCmd;
	// TODO: obviously this type is not represented as PropertyData so can't be bound
	// let's at least use the same type as the UIControl though
	std::vector<UISelect::Pair> mOptions;

	// controls
	#ifdef SELECT_HAS_LABEL
	UILabel*  mLabel;
	#endif
	UISelect* mSelect;
};
