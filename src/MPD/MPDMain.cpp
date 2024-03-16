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

    if (UIBoxContainer* vertical = new UIBoxContainer(UIBoxContainer::EOrientation::Vertical))
    {
        vertical->AddChild(MPDMainSource::Ctrl_TopRow, false, false, 0);
        vertical->AddChild(MPDMainSource::Ctrl_BotRow, false, false, 0);
        uiState.mControls[MPDMainSource::Ctrl_Vertical] = vertical;

        if (UIBoxContainer* top = new UIBoxContainer(UIBoxContainer::EOrientation::Horizontal))
        {
            top->AddChild(MPDMainSource::Ctrl_LabelPre , false, false, 5);
            top->AddChild(MPDMainSource::Ctrl_LabelMain, true,  true,  5);
            top->AddChild(MPDMainSource::Ctrl_LabelPost, false, false, 5);
            uiState.mControls[MPDMainSource::Ctrl_TopRow] = top;
        }

        if (UIBoxContainer* bot = new UIBoxContainer(UIBoxContainer::EOrientation::Horizontal))
        {
            bot->AddChild(MPDMainSource::Ctrl_SeekBar   , true,  true,  5);
            bot->AddChild(MPDMainSource::Ctrl_ButtonPrev, false, false, 2);
            bot->AddChild(MPDMainSource::Ctrl_ButtonPlay, false, false, 2);
            bot->AddChild(MPDMainSource::Ctrl_ButtonNext, false, false, 2);
            uiState.mControls[MPDMainSource::Ctrl_BotRow] = bot;
        }
    }
}

void MPDMainUI::GetUIState(UIState& uiState) const
{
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

MPDMainSource::MPDMainSource(const ConfigFile::Section& configSection, MPD& mpd)
    : Source(configSection)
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
