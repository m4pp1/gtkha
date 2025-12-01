// button which is functionally equivalent to toggle, but is grouped

#pragma once
#include "Loader/Layout/Node/UI/Control/Button/ToggleButtonUILayoutNode.h"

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
		PropertyDef* disableDef = data.Find("releasedCmd");
		disableDef->mFlags &= ~PropertyDef::Flag_ConfigMandatory;

		_Add(data, "filter", &mFilter, PropertyDef::Flag_ConfigMandatory);
		_Add(data, "else", &mElse);
	}
	virtual bool DynamicIsMandatoryPropertyStillMandatory(const PropertyDef& def) const
	{
		if (def.mName == "filter")
		{
			// radios need a filter, unless they are an else
			if (!mInRadioGroup || mElse.Get())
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
	virtual std::recursive_mutex* GetParentDataMutex() override;
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override;
	virtual bool Worker_Message(const UINodeMessage& message) override;
	virtual void Worker_InternalRefresh() override;

	// BaseButtonUILayoutNode
	UIButton* CreateButton(UIFactory* uiFactory) override;

protected:
	friend class RadioGroupLinearContainerLayoutNode;

	// properties
	FixedStringPropertyData mFilter;
	BoolPropertyData mElse = BoolPropertyData(false);

private:
	void ModifyRelatedLockCounts(int delta);

	bool mInRadioGroup = false;
};
