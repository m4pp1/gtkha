#include "Modules/Timer/TimerModule.h"
#include "Layout/Node/UI/UILayoutNode.h"

REGISTER_MODULE_FACTORY(Timer, TimerModule, TimerModule);

class TimerUILayoutNode : public UILayoutNode
{
public:
	TimerUILayoutNode()
		: UILayoutNode()
	{
	}

	virtual THash GetType() const override { return 'LTIM'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override {}

protected:
	void InternalCreateControls(UIFactory* uiFactory)
	{
		mActionLabel = uiFactory->CreateLabel();
		mText = uiFactory->CreateLabel();
		mButton = uiFactory->CreateButton();

		UIBoxContainer::Setup boxSetup;
		boxSetup.AddChild(mActionLabel, true,  true,  5);
		boxSetup.AddChild(mText,        true,  true,  5);
		boxSetup.AddChild(mButton,      false, false);
		UIBoxContainer* vbox = uiFactory->CreateBoxContainer(EOrientation::Vertical, &boxSetup);
		vbox->mParentFill = true;
		mPackingForParent.mFill = true;

		SetMode(Mode::Set);
	}

	void UIEvent(UIControl* control, UINodeMessage& outMessage)
	{
		if (control == mButton)
		{
			Mode nextMode = (mMode == Mode::Set) ? Mode::Run : Mode::Set;
			SetMode(nextMode);
		}

		// don't call Worker_HandleMessage()
		outMessage.mChangedControl = nullptr;
	}

private:
	enum class Mode
	{
		Set,
		Run,
	};

	void SetMode(Mode nextMode)
	{
		if (nextMode == Mode::Set)
		{
			mActionLabel->mLabel = "SET";
			mButton->mLabel = "START";
		}
		else
		{
			mActionLabel->mLabel = "REMAINING";
			mButton->mLabel = "CANCEL";
		}

		mText->mLabel = "HH:MM:SS";

		mMode = nextMode;
	}

	UILabel*  mActionLabel;
	UILabel*  mText;
	UIButton* mButton;

	Mode mMode;
};

TimerModule::TimerModule(const InitParams& initParams)
	: Module(initParams)
{
}

bool TimerModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "timer")
	{
		if (!bTest) *outNode = parentLayoutNode->CreateChild<TimerUILayoutNode>(hNode, init);
		return true;
	}

	return false;
}
