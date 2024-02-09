#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/Device.h"
#include "Util/ConfigFile.h"
#include <gtk/gtk.h>

struct ToggleDevice : public Device
{
	enum class EPropID
	{
		Enabled,
		Num
	};

    enum class EControlID
    {
        Button,
        Num
    };

	std::string mCheck;
	std::string mEnable;
	std::string mDisable;

	ToggleDevice(const TDevicePropertyDefArray& defs) : Device(defs) {}

	virtual void RefreshFrom(const Device& srcDevice) override
	{
		Device::RefreshFrom(srcDevice);

		// since we clone this during Refresh, we need to copy mCheck so Worker_Execute() can use it
		const ToggleDevice& srcToggle = (const ToggleDevice&)srcDevice;
		mCheck = srcToggle.mCheck;
	}
	virtual void CreateUIControls(UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class Toggles : public Reader
{
public:
	Toggles();
	
	virtual Device* CreateDevice() override { return new ToggleDevice(mDefs); }

protected:
	virtual bool Read(const ConfigFile::Section& section, Device* device) override;
    virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	virtual std::string Worker_Describe() const override { return "Toggles"; }

	TDevicePropertyDefArray mDefs;
};
