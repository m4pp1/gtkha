#include "UINode/UINode.h"
#include "Util/Config/HNode.h"

//
//
//

UINode::~UINode()
{
	for(UIControl* control : mControls)
		delete control;
}

//
//
//

//#define BUTTON

struct LabelUINode : UINode
{
	// static
	static const char* Static_GetNodeName() { return "uilabel"; }

	// Reflectable
	virtual THash GetType() const override { return 'LLAB'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "text",   &mText,   PropertyDef::Flag_ConfigParseText);
	}

	// UINode
	LabelUINode()
	{
	}

	virtual void Load(const HNode& hNode) override
	{
		if (const char* value = hNode.GetValue("text"))
			mText.Set(value);		
	}

	virtual void CreateControls(UIFactory* uiFactory) override
	{
		#if !defined(BUTTON)
		mControls.push_back(mLabel = uiFactory->CreateLabel());
		mLabel->mSizeX.Set(100);
		#else
		mControls.push_back(mButton = uiFactory->CreateButton());
		#endif
	}

	virtual void Main_Update() override
	{
		#if !defined(BUTTON)
		mLabel->mLabel.Set(mText.Get());
		#else
		mButton->mLabel.Set(mText.Get());
		#endif
	}

	// properties
	FixedStringPropertyData mText;

	// controls
	#if !defined(BUTTON)
	UILabel* mLabel;
	#else
	UIButton* mButton;
	#endif
};

//
//
//

UINode* CreateUINode(const HNode& hNode)
{
	UINode* ret = nullptr;

	if (hNode.mName == LabelUINode::Static_GetNodeName())
		ret = new LabelUINode;

	if (ret)
		ret->Load(hNode);

	return ret;
}
