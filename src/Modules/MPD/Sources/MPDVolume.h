#pragma once
#include "common.h"
#include "Device/Derived/Basic/Sources/Source.h"
#include "Device/Derived/Basic/BasicDeviceUI.h"

class MPDModule;

class MPDVolumeDeviceUI : public BasicDeviceUI
{
public:
	MPDVolumeDeviceUI(Device* device, UIFactory* uiFactory, MPDModule& mpd)
		: BasicDeviceUI(device, uiFactory)
		, mMPD(mpd)
	{
	}

	MPDModule& mMPD;

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;
};

class MPDVolumeSource : public Source
{
public:
	MPDVolumeSource(const SecretsReader& secretsConfig, MPDModule& mpd);

	virtual Device* CreateDevice() override { return new BasicDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new MPDVolumeDeviceUI(device, uiFactory, mMPD); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	MPDModule& mMPD;
};
