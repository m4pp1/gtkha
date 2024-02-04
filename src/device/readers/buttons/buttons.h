#pragma once
#include "common.h"
#include "device/readers/reader.h"
#include "device/DeviceFactory.h"
#include "device/basicdevice.h"
#include "util/ConfigFile.h"
#include <gtk/gtk.h>

struct ButtonDevice : public BasicDevice
{
	std::string mClick;

	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(int propID, UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class Buttons : public Reader
{
public:
	Buttons();

	virtual Device* CreateDevice() override { return new ButtonDevice; }

protected:
	virtual bool Read(const ConfigFile::Section& section, Device* device) override;
    virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	virtual std::string Worker_Describe() const override { return "Buttons"; }
};
