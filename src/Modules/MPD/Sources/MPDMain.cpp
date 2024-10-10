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

    AddControl(mLabelPre);
    AddControl(mLabelMain);
    AddControl(mLabelPost);
    AddControl(mSeekBar);
    AddControl(mButtonPrev);
    AddControl(mButtonPlay);
    AddControl(mButtonNext);
    AddControl(mVertical);
    AddControl(mTopRow);
    AddControl(mBotRow);
}

// #mpd-deviation: this has always been weird :P
// - the intention has always been to avoid having to create
//   a temporary struct to communicate information between
//   the thing acquiring the information (MPDModule) and this UI.
// - however, this creates the weird quirk of us having a 
//   module which makes UI calls
// - probably at some point we should just accept we need a temporary
void MPDMainUI::CopyDeviceStateToUIControls() const
{
    mMPD.PopulateUI(const_cast<MPDMainUI*>(this));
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
