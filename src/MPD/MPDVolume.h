#pragma once
#include "common.h"
#include "Device/Sources/Source.h"
#include "Device/BasicDeviceUI.h"

// volume comes from 'Source', rather than embedding it within the player
#define SOURCE_VOLUME

class MPD;

class MPDVolumeDeviceUI : public BasicDeviceUI
{
public:
	MPDVolumeDeviceUI(Device* device, MPD& mpd)
		: BasicDeviceUI(device)
		, mMPD(mpd)
	{
	}

	MPD& mMPD;

	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class MPDVolumeSource : public Source
{
public:
	MPDVolumeSource(const ConfigFile::Section& configSection, MPD& mpd);

	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new MPDVolumeDeviceUI(device, mMPD); }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;

private:
	MPD& mMPD;
};
