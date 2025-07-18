#include "Modules/Media/Sources/MediaVolume.h"
#include "Modules/Media/MediaModule.h"
#include "Util/Profile.h"

MediaVolumeSource::MediaVolumeSource(const SecretsReader& secretsConfig, MediaModule& media)
	: Source("mpdvolume", secretsConfig) // section name in yaml should match this
	, mMedia(media)
{
}

void MediaVolumeSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	BasicDevice* device = (BasicDevice*)CreateDevice();

	device->mIniID = device->mSourceID = "MPD"; // 'id' value in yaml should match this
	device->mName.Set("mpdvolume");
	device->mEnabled = mMedia.GetPlayer().IsPlaying();
	device->mValue = mMedia.GetPlayer().GetVolume();

	devices.push_back(device);
}

void MediaVolumeSource::UI_ChangedDeviceProperty(Device& device, DeviceMessage& message) const
{
	//ProfileBlock profile("MediaVolumeSource::UI_ChangedDeviceProperty");

	BasicDevice& basicDevice = (BasicDevice&)device;
	if (message.mChangedProperty == &basicDevice.mEnabled)
	{
		mMedia.GetPlayer().SetPlaying(basicDevice.mEnabled.Get());
	}
	else if (message.mChangedProperty == &basicDevice.mValue)
	{
		mMedia.GetPlayer().SetVolume(basicDevice.mValue.Get());
	}

	message.mChangedProperty = DeviceMessage::PropNone; // don't queue a message to call Worker_HandleDeviceMessage() later
}

bool MediaVolumeSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);
	return true; // while this shouldn't get called in the first place, returning false will just lead to more problems
}
