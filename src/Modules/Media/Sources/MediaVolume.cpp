#include "Modules/Media/Sources/MediaVolume.h"
#include "Modules/Media/MediaModule.h"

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

bool MediaVolumeSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	// stub implementation: move to UI_ChangedDeviceProperty() to avoid lag
	BasicDevice* device = (BasicDevice*)deviceMessage.mDevice;
	if (deviceMessage.mChangedProperty == &device->mEnabled)
	{
		mMedia.GetPlayer().SetPlaying(device->mEnabled.Get());
	}
	else if (deviceMessage.mChangedProperty == &device->mValue)
	{
		mMedia.GetPlayer().SetVolume(device->mValue.Get());
	}

	return true;
}
