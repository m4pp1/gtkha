#include "Modules/Media/Sources/MediaVolume.h"
#include "Modules/Media/MediaModule.h"

//
//
//

// #media-deviation: this calls MediaModule methods directly
// - possibly instead it could read from properties of a Device (or using bindings)
// - however, since multiple DeviceUIs read similar values, there wouldn't be a 1:1 mapping
void MediaVolumeDeviceUI::CopyDeviceStateToUIControls() const
{
	BasicDeviceUI::CopyDeviceStateToUIControls();

	// nothing is currently updating our properties, so update the ui directly
	mButton->mPressed.Set(mMedia.GetPlayer().IsPlaying());
	mSlider->mValue.Set(mMedia.GetPlayer().GetVolume());
}

void MediaVolumeDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	if (control == mButton)
	{
		{
			// read ui
			bool pressed = mButton->mPressed.Get();

			// unusual: apply payload here directly
			mMedia.GetPlayer().SetPlaying(pressed);

			// update other ui elements
			mButton->mPressed.Set(mMedia.GetPlayer().IsPlaying()); // not strictly necessary, but feels right
		}
	}
	else if (control == mSlider)
	{
		{
			float value = mSlider->mValue.Get();

			mMedia.GetPlayer().SetVolume(value);
		}
	}
	else assert(false);

	// don't call Worker_HandleMessage()
    message.mChangedProperty = DeviceMessage::PropNone;
}

//
//
//

MediaVolumeSource::MediaVolumeSource(const SecretsReader& secretsConfig, MediaModule& media)
	: Source("mpdvolume", secretsConfig) // section name in config should match this
	, mMedia(media)
{
}

void MediaVolumeSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	Device* device = CreateDevice();

	//device->mIDInt = 6060842;
	device->mIniID = device->mSourceID = "MPD"; // 'id' value in config should match this
	device->mName.Set("mpdvolume");

	devices.push_back(device);
}

bool MediaVolumeSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);
	return true; // while this shouldn't get called in the first place, returning false will just lead to more problems
}
