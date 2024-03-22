#include "MPD/MPDMain.h"
#include "MPD/MPD.h"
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
    uiState.mControls[MPDMainSource::Ctrl_LabelPre  ]->mSizeX = PrePostLabelWidth;
    uiState.mControls[MPDMainSource::Ctrl_LabelPost ]->mSizeX = PrePostLabelWidth;

    const int ControlSize = 60;
    const int ControlGap = 2;
    for(int i = MPDMainSource::Ctrl_ButtonPrev; i <= MPDMainSource::Ctrl_ButtonNext; ++i)
    {
        uiState.mControls[i]->mSizeX = ControlSize;
        uiState.mControls[i]->mSizeY = ControlSize;
    }

    if (UIBoxContainer* vertical = factory->CreateBoxContainer(UIBoxContainer::EOrientation::Vertical))
    {
        vertical->AddChild(MPDMainSource::Ctrl_TopRow);
        vertical->AddChild(MPDMainSource::Ctrl_BotRow);
        uiState.mControls[MPDMainSource::Ctrl_Vertical] = vertical;

        if (UIBoxContainer* top = factory->CreateBoxContainer(UIBoxContainer::EOrientation::Horizontal))
        {
            top->AddChild(MPDMainSource::Ctrl_LabelPre , false, false, 5);
            top->AddChild(MPDMainSource::Ctrl_LabelMain, true,  true,  5);
            top->AddChild(MPDMainSource::Ctrl_LabelPost, false, false, 5);
            uiState.mControls[MPDMainSource::Ctrl_TopRow] = top;
        }

        if (UIBoxContainer* bot = factory->CreateBoxContainer(UIBoxContainer::EOrientation::Horizontal))
        {
            bot->AddChild(MPDMainSource::Ctrl_SeekBar   , true,  true,  5);
            bot->AddChild(MPDMainSource::Ctrl_ButtonPrev, false, false, ControlGap);
            bot->AddChild(MPDMainSource::Ctrl_ButtonPlay, false, false, ControlGap);
            bot->AddChild(MPDMainSource::Ctrl_ButtonNext, false, false, ControlGap);
            uiState.mControls[MPDMainSource::Ctrl_BotRow] = bot;
        }
    }

    uiState.mUseExpandPackingInParent = true; // see comment in UIState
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

	// don't call Worker_HandleMessage()
    message.mChangedPropID = DeviceMessage::PropID_None;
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
	assert(false);
    return false;
}
