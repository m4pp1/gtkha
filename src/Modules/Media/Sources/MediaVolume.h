#pragma once
#include "common.h"
#include "Device/Derived/Sources/Source.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"

class MediaModule;

class MediaVolumeBasicDevice : public BasicDevice
{
public:
	MediaVolumeBasicDevice(DeviceFactory* owner) : BasicDevice(owner) {}

	virtual void PreRefresh() override;
};

class MediaVolumeSource : public Source
{
public:
	MediaVolumeSource(const SecretsReader& secretsConfig, MediaModule& media);

	virtual Device* CreateDevice() override { return new MediaVolumeBasicDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new BasicDeviceUI(device, uiFactory); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

	//v2: new interface used by BasicDeviceUILayoutNode to reduce need for specialization present in NestDeviceUI
	virtual void UI_ChangedDeviceProperty(Device& device, DeviceMessage& message) const override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

	friend class MediaVolumeBasicDevice;
	void PreRefreshDevice(MediaVolumeBasicDevice* device);

private:
	MediaModule& mMedia;
};
