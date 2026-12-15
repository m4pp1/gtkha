#include "Modules/Timer/TimerModule.h"
#include "Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/ConfigFile.h"
#include "Util/POpenWrapper.h"
#include <cmath>

REGISTER_MODULE_FACTORY(Timer, TimerModule, TimerModule);

class TimerUILayoutNode : public UILayoutNode
{
public:
	TimerUILayoutNode()
		: UILayoutNode()
		//, mSeconds(5)
		, mSeconds(1 * 60)
	{
		mSaveSeconds= mSeconds;

		#if 1 // as well as enabling the timer: fixes startup and breaks one-shot SetEnabled(false)
		mIsTickable = true;
		mIsDynamic = true;
		mUpdateFrequency = 1.0f;
		#endif

		mPackingForParent.mFill = true;
	}
	~TimerUILayoutNode()
	{
		StopAlarm();
	}

	void SetModule(TimerModule* module)
	{
		mModule = module;
	}

	virtual THash GetType() const override { return 'LTIM'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override {}

protected:
	void InternalCreateControls(UIFactory* uiFactory)
	{
		static const char* timerFontDescription = "Nimbus Sans Narrow 40";

		// Set
		{
			mSet.mTime = uiFactory->CreateLabel(UILabel::EEllipsize::None, EAlignment::Left, timerFontDescription);

			UIBoxContainer* hBox;
			{
				mSet.mReset = uiFactory->CreateButton();
				mSet.mReset->mLabel = "RESET";
				mSet.mReset->mSizeX = UIControl::Auto;
				mSet.mReset->mSizeY = UIControl::Auto;

				mSet.mPlus1 = uiFactory->CreateButton();
				mSet.mPlus1->mLabel = "+1M";
				mSet.mPlus1->mSizeX = UIControl::Auto;
				mSet.mPlus1->mSizeY = UIControl::Auto;

				mSet.mPlus5 = uiFactory->CreateButton();
				mSet.mPlus5->mLabel = "+5M";
				mSet.mPlus5->mSizeX = UIControl::Auto;
				mSet.mPlus5->mSizeY = UIControl::Auto;

				mSet.mPlus10 = uiFactory->CreateButton();
				mSet.mPlus10->mLabel = "+10M";
				mSet.mPlus10->mSizeX = UIControl::Auto;
				mSet.mPlus10->mSizeY = UIControl::Auto;

				UIBoxContainer::Setup hSetup;
				hSetup.AddChild(mSet.mReset,  true,  true, 5);
				hSetup.AddChild(mSet.mPlus1,  true,  true, 5);
				hSetup.AddChild(mSet.mPlus5,  true,  true, 5);
				hSetup.AddChild(mSet.mPlus10, true,  true, 0);
				hBox = uiFactory->CreateBoxContainer(EOrientation::Horizontal, &hSetup);
			}

			UIBoxContainer::Setup vSetup;
			vSetup.AddChild(mSet.mTime, true, true, 5);
			vSetup.AddChild(hBox, true, true, 5);
			mSet.mFrame = uiFactory->CreateBoxContainer(EOrientation::Vertical, &vSetup);
		}

		// Run
		{
			mRun.mProgress = uiFactory->CreateProgressBar(timerFontDescription);
			mRun.mProgress->mValue = 1.0f;
			mRun.mProgress->mParentFill = true;

			UIBoxContainer::Setup setup;
			setup.AddChild(mRun.mProgress, true, false); // packing setup best suits progress (hell)
			mRun.mFrame = uiFactory->CreateBoxContainer(EOrientation::Vertical, &setup);
		}

		// Main
		mActionLabel = uiFactory->CreateLabel();
		mActionLabel->mSizeY = ButtonHeight;

		mButton = uiFactory->CreateButton();

		UIBoxContainer::Setup boxSetup;
		boxSetup.AddChild(mActionLabel, false, false, 0);
		boxSetup.AddChild(mSet.mFrame,  true,  true,  5);
		boxSetup.AddChild(mRun.mFrame,  true,  true,  5);
		boxSetup.AddChild(mButton,      false, false);
		UIBoxContainer* vbox = uiFactory->CreateBoxContainer(EOrientation::Vertical, &boxSetup);
		vbox->mParentFill = true;

		SetMode(Mode::Set);
		SetText();
		SetEnabled();
	}

	void UIEvent(UIControl* control, UINodeMessage& outMessage)
	{
		if (control == mButton)
		{
			Mode nextMode = (mMode == Mode::Set) ? Mode::Run : Mode::Set;
			SetMode(nextMode);
		}
		else
		{
			if (control == mSet.mReset)
				mSeconds = 0;
			else if (control == mSet.mPlus1)
				mSeconds += 1 * 60;
			else if (control == mSet.mPlus5)
				mSeconds += 5 * 60;
			else if (control == mSet.mPlus10)
				mSeconds += 10 * 60;
		}

		SetText();
		SetEnabled();

		// don't call Worker_HandleMessage()
		outMessage.mChangedControl = nullptr;
	}

	virtual void Main_Tick(float dt) override
	{
		// let the alarm expire on its own in the background
		std::string dummy;
		if (mAlarm && !mAlarm->Read(dummy))
			StopAlarm();

		if (mMode == Mode::Run)
		{
			// update high resolution value from dt
			if (mSecondsFloat > 0)
			{
				mSecondsFloat -= dt;

				if (mSecondsFloat <= 0)
					StartAlarm(false);
			}

			// update value for ui
			mSeconds = std::max((int)std::ceil(mSecondsFloat), 0);

			SetText();
			CopyUIControlToNative();
		}
	}

private:
	TimerModule* mModule = nullptr;
	POpenWrapper* mAlarm = nullptr;

	enum class Mode
	{
		Set,
		Run,
	};

	void SetMode(Mode nextMode)
	{
		bool isSet = nextMode == Mode::Set;
		if (isSet)
		{
			mActionLabel->mLabel = "<span font=\"Nimbus Sans Narrow 20\">SET</span>";
			mButton->mLabel = "START";

			// cancelling timer: restore saved seconds
			mSeconds = mSaveSeconds;
		}
		else
		{
			mActionLabel->mLabel = "<span font=\"Nimbus Sans Narrow 20\">REMAINING</span>";
			mButton->mLabel = "CANCEL";

			// starting timer: save off mSeconds
			mSaveSeconds = mSeconds;
			mSecondsFloat = (float)mSeconds;

			mFlash = true;
		}

		mSet.mFrame->mVisible = isSet;
		mRun.mFrame->mVisible = !isSet;

		mMode = nextMode;
	}

	void SetEnabled()
	{
		mButton->mEnabled.Set((mMode == Mode::Run) || (mSeconds != 0));
	}

	void SetText()
	{
		int s = mSeconds % 60;
		int m = (mSeconds / 60) % 60;
		int h = (mSeconds / 60) / 60;

		char text[256];
		sprintf(text, "%02d:%02d:%02d", h, m, s);

		if (mMode == Mode::Set)
		{
			mSet.mTime->mLabel = text;
		}
		else if (mMode == Mode::Run)
		{
			float progress = (float)mSeconds / (float)mSaveSeconds;
			mRun.mProgress->mValue = progress;

			bool visible = (mSeconds > 0) || mFlash;
			mRun.mProgress->mLabel = visible ? text : "";

			if (!mSeconds)
			{
				mFlash = !mFlash;

				if (!mFlash)
					StartAlarm(true);
			}
		}
	}

	void StartAlarm(bool repeating)
	{
		printf("there's an alarm going on\n");
		if (mModule)
		{
			std::string& alarm = repeating ? mModule->mRepeatAlarmCmd : mModule->mOnceAlarmCmd;
			if (alarm.length())
			{
				// we don't want to just system() the alarm, or we won't flash nicely
				// so spawn a child process

				StopAlarm();
				mAlarm = POpenWrapper::Open(alarm.c_str());
			}
		}
	}

	void StopAlarm()
	{
		delete mAlarm;
		mAlarm = nullptr;
	}

	UILabel*  mActionLabel;

	struct SetUI
	{
		UIBoxContainer* mFrame;
		UILabel*  mTime;

		UIButton* mReset;
		UIButton* mPlus1;
		UIButton* mPlus5;
		UIButton* mPlus10;
	} mSet;

	struct RunUI
	{
		UIBoxContainer* mFrame;

		UIProgressBar* mProgress;
	} mRun;

	UIButton* mButton;
	float mSecondsFloat;
	int mSeconds;
	int mSaveSeconds;
	bool mFlash;

	Mode mMode;
};

TimerModule::TimerModule(const InitParams& initParams)
	: Module(initParams)
{
	if (const char* alarm = initParams.mModuleConfig.GetValue("onceAlarmCmd"))
		mOnceAlarmCmd = alarm;

	if (const char* alarm = initParams.mModuleConfig.GetValue("repeatAlarmCmd"))
		mRepeatAlarmCmd = alarm;
}

bool TimerModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "timer")
	{
		if (!bTest)
		{
			TimerUILayoutNode* timer = parentLayoutNode->CreateChild<TimerUILayoutNode>(hNode, init);
			timer->SetModule(this);
			*outNode = timer;
		}
		return true;
	}

	return false;
}
