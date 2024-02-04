#pragma once
#include "common.h"
#include "device/readers/reader.h"
#include "device/basicdevice.h"
#include "util/ConfigFile.h"
#include <gtk/gtk.h>

struct ToggleDevice : public BasicDevice
{
	std::string mCheck;
	std::string mEnable;
	std::string mDisable;

	virtual void RefreshFrom(const Device& srcDevice) override
	{
		Device::RefreshFrom(srcDevice);

		// since we clone this during Refresh, we need to copy mCheck so Worker_Execute() can use it
		const ToggleDevice& srcToggle = (const ToggleDevice&)srcDevice;
		mCheck = srcToggle.mCheck;
	}
	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(int propID, UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class Toggles : public Reader
{
public:
	Toggles();
	
	virtual Device* CreateDevice() override { return new ToggleDevice; }

protected:
	virtual bool Read(const ConfigFile::Section& section, Device* device) override;
    virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	virtual std::string Worker_Describe() const override { return "Toggles"; }
};
