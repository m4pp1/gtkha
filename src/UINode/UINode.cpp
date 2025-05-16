#include "UINode/UINode.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "Device/Refresh.h" // not ideal
#include "Util/ParseText.h"
#include "Util/Exec.h"

//
//
//

static UIMain* gUIMain;

void UINode::Static_SetUIMain(UIMain* uiMain)
{
	gUIMain = uiMain;
}

UINode::UINode()
	: mUpdateFrequency(RefreshHandler::DefaultUpdateFrequency)
{
}


UINode::~UINode()
{
	for(UIControl* control : mControls)
		delete control;
}

void UINode::Load(const HNode& hNode)
{
	// TODO: serialize mUpdateFrequency
}

void UINode::RegisterForRefresh(RefreshHandler& refresh)
{
	if (mIsDynamic)
		refresh.AddUINode(this, mUpdateFrequency);
}

void UINode::Main_Update()
{
	// note: LiveDevice::CopyUIControlToNative sets a flag around this call
	//       to prevent LiveDevice::Static_DeviceCommon() from stomping code assigned data over refresh data
	gUIMain->CopyUIControlToNative(mControls);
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
		UINode::Load(hNode);

		if (const char* value = hNode.GetValue("text"))
			mText.Set(value);
		if (const char* value = hNode.GetValue("getCmd"))
		{
			mGetCmd.Set(value);
			mIsDynamic = true;
		}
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

	virtual void Worker_Refresh() override
	{
		if (const char* cmd = mGetCmd.Get(); strlen(cmd))
		{
			Exec::TStringArray lines;
			int ret = Exec::Run(cmd, false, &lines);
			if (ret == 0)
				if (lines.size())
					mText.Set(ParseText(lines[0]).c_str());
		}
	}

	virtual void Main_Update() override
	{
		#if !defined(BUTTON)
		mLabel->mLabel.Set(mText.Get());
		#else
		mButton->mLabel.Set(mText.Get());
		#endif

		UINode::Main_Update();
	}

	// properties
	FixedStringPropertyData mText;
	FixedStringPropertyData mGetCmd;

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
