#include "Modules/MPD/Sources/MPDVolume.h"
#include "Modules/MPD/MPDModule.h"

//
//
//

void MPDVolumeDeviceUI::GetUIState(UIState& uiState) const
{
	BasicDeviceUI::GetUIState(uiState);

	// nothing is currently updating our properties, so update the ui directly
	GetUIEnabledButton(uiState).mPressed.Set(mMPD.IsPlaying());
	GetUIValueSlider(uiState).mValue.Set(mMPD.GetVolume());
}

void MPDVolumeDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
	switch(controlID)
	{
	case BasicDeviceUI::Ctrl_Button:
		{
			// read ui
			bool pressed = uiState.ToggleButton(BasicDeviceUI::Ctrl_Button).mPressed.Get();

			// unusual: apply payload here directly
			mMPD.SetPlaying(pressed);

			// update other ui elements
			GetUIEnabledButton(uiState).mPressed.Set(mMPD.IsPlaying()); // not strictly necessary, but feels right
		}
		break;

	case BasicDeviceUI::Ctrl_Slider:
		{
			float value = uiState.Slider(BasicDeviceUI::Ctrl_Slider).mValue.Get();

			mMPD.SetVolume(value);
		}
		break;
	}

	// don't call Worker_HandleMessage()
    message.mChangedProperty = DeviceMessage::PropNone;
}

//
//
//

MPDVolumeSource::MPDVolumeSource(const SecretsReader& secretsConfig, MPDModule& mpd)
	: Source("mpdvolume", secretsConfig) // section name in config should match this
	, mMPD(mpd)
{
}

void MPDVolumeSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	Device* device = CreateDevice();

	//device->mIDInt = 6060842;
	device->mIniID = device->mSourceID = "MPD"; // 'id' value in config should match this
	device->mName.Set("mpdvolume");

	devices.push_back(device);
}

bool MPDVolumeSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);
	return true; // while this shouldn't get called in the first place, returning false will just lead to more problems
}
