#include "Modules/MPD/Sources/MPDMain.h"
#include "Modules/MPD/MPDModule.h"
#include "Device/DeviceMessage.h"

//
//
//

MPDMainUI::MPDMainUI(Device* device, UIFactory* uiFactory, MPDModule& mpd)
	: DeviceUI(device, uiFactory)
	, mMPD(mpd)
{
	mLabelPre  = uiFactory->CreateLabel();
	mLabelMain = uiFactory->CreateLabel(UILabel::EEllipsize::Start);
	mLabelPost = uiFactory->CreateLabel();

    mSeekBar  = uiFactory->CreateSlider(false);

    mButtonPrev = uiFactory->CreateButton(UIButton::EChildType::Icon, "media-skip-backward");
    mButtonPlay = uiFactory->CreateToggleButton(UIButton::EChildType::Icon, "media-playback-start");
    mButtonNext = uiFactory->CreateButton(UIButton::EChildType::Icon, "media-skip-forward");

    const int PrePostLabelWidth = 80;
    mLabelPre ->mSizeX.Set(PrePostLabelWidth);
    mLabelPost->mSizeX.Set(PrePostLabelWidth);

    const int ControlSize = 60;
    const int ControlGap = 2;
    UIControl* control[] = { mButtonPrev, mButtonPlay, mButtonNext };
    for(int i = 0; i < sizeof(control) / sizeof(control[0]); ++i)
    {
        control[i]->mSizeX.Set(ControlSize);
        control[i]->mSizeY.Set(ControlSize);
    }

    // i suspect technically there's no longer any need to create layout as a deferred process, 
    // as the newer design means components are created on the fly.
    // we could probably just create our setup on the stack and pass it in directly.
    if (UIBoxContainer::Setup* vertical = new UIBoxContainer::Setup(EOrientation::Vertical))
    {
        if (UIBoxContainer::Setup* top = new UIBoxContainer::Setup(EOrientation::Horizontal))
        {
            top->AddChild(mLabelPre , false, false, 5);
            top->AddChild(mLabelMain, true,  true,  5);
            top->AddChild(mLabelPost, false, false, 5);
            mTopRow = uiFactory->CreateBoxContainer(top);
        }

        if (UIBoxContainer::Setup* bot = new UIBoxContainer::Setup(EOrientation::Horizontal))
        {
            bot->AddChild(mSeekBar   , true,  true,  5);
            bot->AddChild(mButtonPrev, false, false, ControlGap);
            bot->AddChild(mButtonPlay, false, false, ControlGap);
            bot->AddChild(mButtonNext, false, false, ControlGap);
            mBotRow = uiFactory->CreateBoxContainer(bot);
        }

        vertical->AddChild(mTopRow);
        vertical->AddChild(mBotRow);
        mVertical = uiFactory->CreateBoxContainer(vertical);
    }
}

void MPDMainUI::CopyDeviceStateToUIControls() const
{
	const MPDModule::State& state = mMPD.GetState();

	mSeekBar->mEnabled = false;
	mSeekBar->mStep.Set(0.05f);

	mButtonPrev->mEnabled = mButtonPlay->mEnabled = mButtonNext->mEnabled = false;

	if (state.mValid)
	{
		mVertical->mEnabled = mTopRow->mEnabled = mBotRow->mEnabled = true;

		{
			{
				mButtonPrev->mEnabled = mButtonPlay->mEnabled = mButtonNext->mEnabled = true;
				mButtonPlay->mPressed.Set(state.mIsPlaying);

				int curr_track = state.mTrackCur;
				int num_tracks = state.mTrackMax;

				unsigned curr = state.mTimeSecsCur;
				unsigned leng = state.mTimeSecsMax;
				float progress = state.mProgress;
				mSeekBar->mValue.Set(progress);
				mSeekBar->mEnabled = true;

				char text[256];
				sprintf(text, "%02d/%02d %dm%02ds", 
					curr_track >=0 ? (curr_track + 1) : curr_track, num_tracks,
					curr / 60, curr % 60);
				mLabelPre->mLabel.Set(text);

				unsigned negativecurr = leng - curr;
				sprintf(text, "-%dm%02ds", negativecurr / 60, negativecurr % 60);
				mLabelPost->mLabel.Set(text);
			}

			mLabelMain->mLabel.Set(state.mDetail);
		}
	}
}

void MPDMainUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
    if (control == mSeekBar)
        mMPD.UI_Seek(mSeekBar->mValue.Get());
    else if (control == mButtonPrev)
        mMPD.UI_ClickPrev();
    else if (control == mButtonPlay)
        mMPD.TogglePause(); // TODO: probably should be more similar to MPDVolumeDeviceUI::UIControlStateChangedUpdateDevice()
    else if (control == mButtonNext)
        mMPD.UI_ClickNext();

	// don't call Worker_HandleMessage()
    message.mChangedProperty = DeviceMessage::PropNone;
}

//
//
//

MPDMainSource::MPDMainSource(const SecretsReader& secretsConfig, MPDModule& mpd)
    : Source("mpdmain", secretsConfig)
    , mMPD(mpd)
{
}

void MPDMainSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
    if (mMPD.IsConnected())
    {
    	MPDMainDevice* device = (MPDMainDevice*)CreateDevice();
    	device->mIDInt = 0;
        device->mSourceID = "mpdmain";   // handle to identify Device (unused here)
        device->mIniID = "mpdmain";      // we'll match against this in the ini file
    	device->mName.Set("mpdmain");    // label (unused here)
        device->mPlaying.mValue = false; // unused at time of writing, but retaining

        devices.push_back(device);
    }
}

bool MPDMainSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);
    return true; // while this shouldn't get called in the first place, returning false will just lead to more problems
}
