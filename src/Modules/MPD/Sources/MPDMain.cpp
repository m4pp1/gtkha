#include "Modules/MPD/Sources/MPDMain.h"
#include "Modules/MPD/MPDModule.h"
#include "Device/DeviceMessage.h"

//
//
//

void MPDMainUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	uiState.mControls.resize(MPDMainSource::Ctrl_Num);

	uiState.mControls[MPDMainSource::Ctrl_LabelPre  ] = factory->CreateLabel();
	uiState.mControls[MPDMainSource::Ctrl_LabelMain ] = factory->CreateLabel(UILabel::EEllipsize::Start);
	uiState.mControls[MPDMainSource::Ctrl_LabelPost ] = factory->CreateLabel();

    uiState.mControls[MPDMainSource::Ctrl_SeekBar  ]  = factory->CreateSlider(false);

    uiState.mControls[MPDMainSource::Ctrl_ButtonPrev] = factory->CreateButton(UIButton::EChildType::Icon, "media-skip-backward");
    uiState.mControls[MPDMainSource::Ctrl_ButtonPlay] = factory->CreateToggleButton(UIButton::EChildType::Icon, "media-playback-start");
    uiState.mControls[MPDMainSource::Ctrl_ButtonNext] = factory->CreateButton(UIButton::EChildType::Icon, "media-skip-forward");

    const int PrePostLabelWidth = 80;
    uiState.mControls[MPDMainSource::Ctrl_LabelPre  ]->mSizeX.Set(PrePostLabelWidth);
    uiState.mControls[MPDMainSource::Ctrl_LabelPost ]->mSizeX.Set(PrePostLabelWidth);

    const int ControlSize = 60;
    const int ControlGap = 2;
    for(int i = MPDMainSource::Ctrl_ButtonPrev; i <= MPDMainSource::Ctrl_ButtonNext; ++i)
    {
        uiState.mControls[i]->mSizeX.Set(ControlSize);
        uiState.mControls[i]->mSizeY.Set(ControlSize);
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
            uiState.mControls[MPDMainSource::Ctrl_TopRow] = factory->CreateBoxContainer(top);
        }

        if (UIBoxContainer::Setup* bot = new UIBoxContainer::Setup(EOrientation::Horizontal))
        {
            bot->AddChild(MPDMainSource::Ctrl_SeekBar   , true,  true,  5);
            bot->AddChild(MPDMainSource::Ctrl_ButtonPrev, false, false, ControlGap);
            bot->AddChild(MPDMainSource::Ctrl_ButtonPlay, false, false, ControlGap);
            bot->AddChild(MPDMainSource::Ctrl_ButtonNext, false, false, ControlGap);
            uiState.mControls[MPDMainSource::Ctrl_BotRow] = factory->CreateBoxContainer(bot);
        }

        vertical->AddChild(MPDMainSource::Ctrl_TopRow);
        vertical->AddChild(MPDMainSource::Ctrl_BotRow);
        uiState.mControls[MPDMainSource::Ctrl_Vertical] = factory->CreateBoxContainer(vertical);
    }

    uiState.mUseExpandPackingInParent = true; // see comment in UIState
}

void MPDMainUI::GetUIState(UIState& uiState) const
{
    mMPD.PopulateUI(uiState);
}

void MPDMainUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
    switch(controlID)
    {
    case MPDMainSource::Ctrl_SeekBar:
        mMPD.UI_Seek(uiState.Slider(MPDMainSource::Ctrl_SeekBar).mValue.Get());
        break;
    case MPDMainSource::Ctrl_ButtonPrev:
        mMPD.UI_ClickPrev();
        break;
    case MPDMainSource::Ctrl_ButtonPlay:
        mMPD.TogglePause(); // TODO: probably should be more similar to MPDVolumeDeviceUI::UIStateChanged()
        break;
    case MPDMainSource::Ctrl_ButtonNext:
        mMPD.UI_ClickNext();
        break;
    }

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
