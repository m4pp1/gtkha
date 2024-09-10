#include "Modules/MPD/Sources/MPDMain.h"
#include "Modules/MPD/MPDModule.h"
#include "Device/DeviceMessage.h"

//
//
//

void MPDMainUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	mLabelPre  = factory->CreateLabel();
	mLabelMain = factory->CreateLabel(UILabel::EEllipsize::Start);
	mLabelPost = factory->CreateLabel();

    mSeekBar  = factory->CreateSlider(false);

    mButtonPrev = factory->CreateButton(UIButton::EChildType::Icon, "media-skip-backward");
    mButtonPlay = factory->CreateToggleButton(UIButton::EChildType::Icon, "media-playback-start");
    mButtonNext = factory->CreateButton(UIButton::EChildType::Icon, "media-skip-forward");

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
            top->AddChild(MPDMainSource::Ctrl_LabelPre , false, false, 5);
            top->AddChild(MPDMainSource::Ctrl_LabelMain, true,  true,  5);
            top->AddChild(MPDMainSource::Ctrl_LabelPost, false, false, 5);
            mTopRow = factory->CreateBoxContainer(top);
        }

        if (UIBoxContainer::Setup* bot = new UIBoxContainer::Setup(EOrientation::Horizontal))
        {
            bot->AddChild(MPDMainSource::Ctrl_SeekBar   , true,  true,  5);
            bot->AddChild(MPDMainSource::Ctrl_ButtonPrev, false, false, ControlGap);
            bot->AddChild(MPDMainSource::Ctrl_ButtonPlay, false, false, ControlGap);
            bot->AddChild(MPDMainSource::Ctrl_ButtonNext, false, false, ControlGap);
            mBotRow = factory->CreateBoxContainer(bot);
        }

        vertical->AddChild(MPDMainSource::Ctrl_TopRow);
        vertical->AddChild(MPDMainSource::Ctrl_BotRow);
        mVertical = factory->CreateBoxContainer(vertical);
    }

    // TODO: it's *essential* we keep this order, due to the use of indices in the AddChild() calls above
    uiState.mControls.push_back(mLabelPre);
    uiState.mControls.push_back(mLabelMain);
    uiState.mControls.push_back(mLabelPost);
    uiState.mControls.push_back(mSeekBar);
    uiState.mControls.push_back(mButtonPrev);
    uiState.mControls.push_back(mButtonPlay);
    uiState.mControls.push_back(mButtonNext);
    uiState.mControls.push_back(mVertical);
    uiState.mControls.push_back(mTopRow);
    uiState.mControls.push_back(mBotRow);

    uiState.mUseExpandPackingInParent = true; // see comment in UIState
}

void MPDMainUI::GetUIState(UIState& uiState) const
{
    mMPD.PopulateUI(const_cast<MPDMainUI*>(this));
}

void MPDMainUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
{
    if (control == mSeekBar)
        mMPD.UI_Seek(mSeekBar->mValue.Get());
    else if (control == mButtonPrev)
        mMPD.UI_ClickPrev();
    else if (control == mButtonPlay)
        mMPD.TogglePause(); // TODO: probably should be more similar to MPDVolumeDeviceUI::UIStateChanged()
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
