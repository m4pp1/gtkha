#include "Modules/MPD/Sources/MPDVolume.h"
#include "Modules/MPD/MPDModule.h"

//
//
//

// #mpd-deviation: this calls MPDModule methods directly
// - possibly instead it could read from properties of a Device (or using bindings)
// - however, since multiple DeviceUIs read similar values, there wouldn't be a 1:1 mapping
void MPDVolumeDeviceUI::CopyDeviceStateToUIControls() const
{
	BasicDeviceUI::CopyDeviceStateToUIControls();

	// nothing is currently updating our properties, so update the ui directly
	mButton->mPressed.Set(mMPD.IsPlaying());
	mSlider->mValue.Set(mMPD.GetVolume());
}

void MPDVolumeDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	if (control == mButton)
	{
		{
			// read ui
			bool pressed = mButton->mPressed.Get();

			// unusual: apply payload here directly
			mMPD.SetPlaying(pressed);

			// update other ui elements
			mButton->mPressed.Set(mMPD.IsPlaying()); // not strictly necessary, but feels right
		}
	}
	else if (control == mSlider)
	{
		{
			float value = mSlider->mValue.Get();

			mMPD.SetVolume(value);
		}
	}
	else assert(false);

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
