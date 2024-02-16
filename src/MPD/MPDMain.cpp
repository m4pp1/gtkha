#include "MPD/MPDMain.h"
#include "MPD/MPD.h"

//
//
//

void MPDMainUI::CreateUIControls(UIState& uiState)
{
	uiState.mControls.resize(MPDMainSource::Ctrl_Num);

	uiState.mControls[MPDMainSource::Ctrl_LabelPre  ] = new UILabel;
	uiState.mControls[MPDMainSource::Ctrl_LabelMain ] = new UILabel;
	uiState.mControls[MPDMainSource::Ctrl_LabelPost ] = new UILabel;

    uiState.mControls[MPDMainSource::Ctrl_SeekBar  ]  = new UISlider;

    uiState.mControls[MPDMainSource::Ctrl_ButtonPrev] = new UIButton(UIButton::EChildType::Icon, "media-skip-backward");
    uiState.mControls[MPDMainSource::Ctrl_ButtonPlay] = new UIToggleButton(UIButton::EChildType::Icon, "media-playback-start");
    uiState.mControls[MPDMainSource::Ctrl_ButtonNext] = new UIButton(UIButton::EChildType::Icon, "media-skip-forward");
}

void MPDMainUI::GetUIState(UIState& uiState) const
{
	UILabel& uiLabelPre  = uiState.Label(MPDMainSource::Ctrl_LabelPre);
	UILabel& uiLabelMain = uiState.Label(MPDMainSource::Ctrl_LabelMain);
	UILabel& uiLabelPost = uiState.Label(MPDMainSource::Ctrl_LabelPost);

    UISlider& uiSeekBar = uiState.Slider(MPDMainSource::Ctrl_SeekBar);

    UIButton& uiButtonPrev = uiState.Button(MPDMainSource::Ctrl_ButtonPrev);
    UIToggleButton& uiButtonPlay = uiState.ToggleButton(MPDMainSource::Ctrl_ButtonPlay);
    UIButton& uiButtonNext = uiState.Button(MPDMainSource::Ctrl_ButtonNext);

	uiLabelPre.mVisible = uiLabelMain.mVisible = uiLabelPost.mVisible = true;
	uiLabelPre.mEnabled = uiLabelMain.mEnabled = uiLabelPost.mEnabled = mDevice->mValid;

    uiLabelPre.mLabel  = "Pre";
    uiLabelMain.mLabel = "Main";
    uiLabelPost.mLabel = "Post";

    // TODO: icon support
    uiButtonPrev.mLabel = "Prev";
    uiButtonPlay.mLabel = "Play";
    uiButtonNext.mLabel = "Next";

    mMPD.PopulateUI(uiState);
}

void MPDMainUI::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
    switch(propID)
    {
    case MPDMainSource::Ctrl_SeekBar:
        mMPD.UI_Seek(uiState.Slider(MPDMainSource::Ctrl_SeekBar).mValue);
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
}

//
//
//

MPDMainSource::MPDMainSource(const ConfigFile& config, MPD& mpd)
    : Source(config, "mpdmain")
    , mMPD(mpd)
{
}

void MPDMainSource::Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices)
{
    if (mMPD.IsConnected())
    {
    	Device* device = CreateDevice();
    	device->mIDInt = 0;
        device->mSourceID = "mpdmain";   // handle to identify Device (unused here)
        device->mIniID = "mpdmain";      // we'll match against this in the ini file
    	device->mPrettyName = "mpdmain"; // label (unused here)

        devices.push_back(device);
    }
}

bool MPDMainSource::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
    return false;
}
