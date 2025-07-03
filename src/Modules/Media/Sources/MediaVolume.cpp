#include "Modules/Media/Sources/MediaVolume.h"
#include "Modules/Media/MediaModule.h"

//
//
//

void MediaVolumeDeviceUI::CopyDeviceStateToUIControls() const
{
	BasicDeviceUI::CopyDeviceStateToUIControls();

	// nothing is currently updating our Control Properties, so update them directly here
	// - arguably we could rework the Player to be Reflectable, 
	//   implement these as Properties and use Bindings
	//   (bidirectional would also remove the need for our UIControlStateChangedUpdateDevice),
	//   but that would be binding to something other than the Device
	// - or, we implement them in the Device, which then also needs coupling to the Player
	// - probably the first is better, though it can't use commmon code.
	//   but neither are particularly pretty, so we keep this simple clunky option for now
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
