#pragma once
#include "common.h"
#include "Device/Derived/Sources/Source.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"

class MediaModule;

class MediaVolumeDeviceUI : public BasicDeviceUI
{
public:
	MediaVolumeDeviceUI(Device* device, UIFactory* uiFactory, MediaModule& media)
		: BasicDeviceUI(device, uiFactory)
		, mMedia(media)
	{
	}

	MediaModule& mMedia;

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;
};

class MediaVolumeSource : public Source
{
public:
	MediaVolumeSource(const SecretsReader& secretsConfig, MediaModule& media);

	virtual Device* CreateDevice() override { return new BasicDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new MediaVolumeDeviceUI(device, uiFactory, mMedia); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	MediaModule& mMedia;
};
