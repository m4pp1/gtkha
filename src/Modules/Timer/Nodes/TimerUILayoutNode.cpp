#include "Modules/Timer/Nodes/TimerUILayoutNode.h"
#include "Modules/Timer/TimerModule.h"
#include "Util/POpenWrapper.h"
#include "Util/Exec.h"
#include <cmath>

#define TEXT_PREFIX "<span font=\"Nimbus Sans Narrow 24\">"
#define TEXT_SUFFIX "</span>"

TimerUILayoutNode::TimerUILayoutNode()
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

TimerUILayoutNode::~TimerUILayoutNode()
{
	StopAlarm();
}

void TimerUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	static const char* timerFontDescription = "Nimbus Sans Narrow 40";

	// Set
	{
		mSet.mTime = uiFactory->CreateLabel(UILabel::EEllipsize::None, EAlignment::Left, timerFontDescription);

		UIBoxContainer* hBox;
		{
			mSet.mReset = uiFactory->CreateButton();
			mSet.mReset->mLabel = TEXT_PREFIX "0" TEXT_SUFFIX;
			mSet.mReset->mSizeX = UIControl::Auto;
			mSet.mReset->mSizeY = UIControl::Auto;

			mSet.mPlus1 = uiFactory->CreateButton();
			mSet.mPlus1->mLabel = TEXT_PREFIX "+\n1M" TEXT_SUFFIX;
			mSet.mPlus1->mSizeX = UIControl::Auto;
			mSet.mPlus1->mSizeY = UIControl::Auto;

			mSet.mPlus5 = uiFactory->CreateButton();
			mSet.mPlus5->mLabel = TEXT_PREFIX "+\n5M" TEXT_SUFFIX;
			mSet.mPlus5->mSizeX = UIControl::Auto;
			mSet.mPlus5->mSizeY = UIControl::Auto;

			mSet.mPlus10 = uiFactory->CreateButton();
			mSet.mPlus10->mLabel = TEXT_PREFIX "+\n10M" TEXT_SUFFIX;
			mSet.mPlus10->mSizeX = UIControl::Auto;
			mSet.mPlus10->mSizeY = UIControl::Auto;

			UIBoxContainer::Setup hSetup;
			hSetup.mHomogeneous = true;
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

void TimerUILayoutNode::UIEvent(UIControl* control, UINodeMessage& outMessage)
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

void TimerUILayoutNode::Main_Tick(float dt)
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

void TimerUILayoutNode::SetMode(Mode nextMode)
{
	bool isRun = nextMode == Mode::Run;
	if (isRun)
	{
		mActionLabel->mLabel = "<span font=\"Nimbus Sans Narrow 20\">REMAINING</span>";
		mButton->mLabel = TEXT_PREFIX "CANCEL" TEXT_SUFFIX;

		// starting timer: save off mSeconds
		mSaveSeconds = mSeconds;
		mSecondsFloat = (float)mSeconds;

		mFlash = true;

		DisableScreenSaver(true);
	}
	else
	{
		mActionLabel->mLabel = "<span font=\"Nimbus Sans Narrow 20\">SET</span>";
		mButton->mLabel = TEXT_PREFIX "START" TEXT_SUFFIX;

		// cancelling timer: restore saved seconds
		mSeconds = mSaveSeconds;

		DisableScreenSaver(false);

		// unduck audio if we need to
		if (mModule && mDucked)
		{
			mModule->DuckPlayer(-1);
			mDucked = false;
		}
	}

	mRun.mFrame->mVisible = isRun;
	mSet.mFrame->mVisible = !isRun;

	mMode = nextMode;
}

void TimerUILayoutNode::SetEnabled()
{
	mButton->mEnabled.Set((mMode == Mode::Run) || (mSeconds != 0));
}

void TimerUILayoutNode::SetText()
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

void TimerUILayoutNode::StartAlarm(bool repeating)
{
	printf("there's an alarm going on\n");
	if (mModule)
	{
		// duck audio
		if (mModule && !mDucked)
		{
			mDucked = true;
			mModule->DuckPlayer(1);
		}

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

void TimerUILayoutNode::StopAlarm()
{
	delete mAlarm;
	mAlarm = nullptr;
}

// - this implementation is a bit weird, as we do the disabling by bangs (as there's no c++ interface),
//   so don't really have any awareness of if there even is a screen saver.
// - consider refactoring the bang hooking to the base class to call public virtual methods.
//   tbh we could also consider exposing a 'supress(bool)' interface with an internal 'supressed' counter,
//   this moves all the logic into screen saver
void TimerUILayoutNode::DisableScreenSaver(bool disable)
{
	if (disable)
	{
		// if screen saver is enabled, disable it and note that we disabled it
		// quirk: if there is no screen saver, afaics we'll think we disabled it, but that's not too bad
		bool currentlyEnabled = (Exec::Run("!ss_is_enabled", false) == 0); // flipped test: Exec() returns 0 for success
		if (currentlyEnabled)
		{
			Exec::Run("!ss_disable", false);
			mDisabledScreenSaver = true;
		}
	}
	else
	{
		// if we disabled the screen saver, enable it again
		// (there's an argument we should check if it's currentlyEnabled first, but i'm not convinced right now)
		if (mDisabledScreenSaver)
			Exec::Run("!ss_enable", false);
		mDisabledScreenSaver = false;
	}
}
