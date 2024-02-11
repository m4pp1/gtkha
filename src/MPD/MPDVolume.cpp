#include "MPD/MPDVolume.h"
#include "MPD/MPD.h"

//
//
//

void MPDVolumeDeviceUI::GetUIState(UIState& uiState) const
{
	BasicDeviceUI::GetUIState(uiState);

	// nothing is currently updating our properties, so update the ui directly
	GetUIEnabledButton(uiState).mPressed = mMPD.IsPlaying();
	GetUIValueSlider(uiState).mValue = mMPD.GetVolume();
}

void MPDVolumeDeviceUI::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	switch(propID)
	{
	case BasicDeviceFactory::Prop_Enabled:
		{
			// read ui
			bool pressed = uiState.ToggleButton(propID).mPressed;

			// unusual: apply payload here directly
			mMPD.SetPlaying(pressed);

			// update other ui elements
			GetUIEnabledButton(uiState).mPressed = mMPD.IsPlaying(); // not strictly necessary, but feels right
		}
		break;

	case BasicDeviceFactory::Prop_Value:
		{
			float value = uiState.Slider(propID).mValue;

			mMPD.SetVolume(value);
		}
		break;
	}
}

//
//
//

MPDVolumeSource::MPDVolumeSource(const ConfigFile& config, MPD& mpd)
	: Source(config, "mpd") // TODO: should pass "mpdvolume" to base ctor then fix ini files to reference that instead
	, mMPD(mpd)
{
}

void MPDVolumeSource::Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices)
{
#ifdef SOURCE_VOLUME
	Device* device = CreateDevice();

	//device->mIDInt = 6060842;
	device->mIniID = device->mSourceID = device->mPrettyName = "mpd";

	devices.push_back(device);
#endif
}

bool MPDVolumeSource::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	// note: EnabledClicked/ValueChanged() will still cause this to be called
	// but since we needed to update the ui from the result, payload is there instead

	return true;
}
