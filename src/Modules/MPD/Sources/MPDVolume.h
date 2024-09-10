#pragma once
#include "common.h"
#include "Device/Basic/Sources/Source.h"
#include "Device/Basic/BasicDeviceUI.h"

class MPDModule;

class MPDVolumeDeviceUI : public BasicDeviceUI
{
public:
	MPDVolumeDeviceUI(Device* device, MPDModule& mpd)
		: BasicDeviceUI(device)
		, mMPD(mpd)
	{
	}

	MPDModule& mMPD;

	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;
};

class MPDVolumeSource : public Source
{
public:
	MPDVolumeSource(const SecretsReader& secretsConfig, MPDModule& mpd);

	virtual Device* CreateDevice() override { return new BasicDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new MPDVolumeDeviceUI(device, mMPD); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	MPDModule& mMPD;
};
