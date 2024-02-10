#include "MPD/MPDMain.h"
#include "MPD/MPD.h"

//
//
//

void MPDMainUI::CreateUIControls(UIState& uiState)
{
	uiState.mControls.resize(MPDMainSource::Ctrl_Num);
	uiState.mControls[MPDMainSource::Ctrl_DummyButton] = new UIButton;
}

void MPDMainUI::GetUIState(UIState& uiState) const
{
}

void MPDMainUI::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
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
