#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/Device.h"
#include "Util/ConfigFile.h"
#include <gtk/gtk.h>

struct ButtonDevice : public Device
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

	std::string mClick;

	ButtonDevice(DeviceFactory* owner, const TDevicePropertyDefArray& defs) : Device(owner, defs) {}

	virtual void CreateUIControls(UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class Buttons : public Reader
{
public:
	Buttons();

	virtual Device* CreateDevice() override { return new ButtonDevice(this, mDefs); }

protected:
	virtual bool Read(const ConfigFile::Section& section, Device* device) override;
    virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	virtual std::string Worker_Describe() const override { return "Buttons"; }

	TDevicePropertyDefArray mDefs;
};
