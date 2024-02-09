#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/Device.h"
#include "Util/ConfigFile.h"
#include <gtk/gtk.h>

struct ToggleDevice : public Device
{
	ToggleDevice(DeviceFactory* owner, const TDevicePropertyDefArray& defs) : Device(owner, defs) {}

	virtual void CreateUIControls(UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class Toggles : public Reader
{
public:
	static constexpr int Prop_Enabled    = 0;
	static constexpr int Prop_CheckCmd   = 1;
	static constexpr int Prop_EnableCmd  = 2;
	static constexpr int Prop_DisableCmd = 3;
	static constexpr int Prop_Num        = 4;

	static constexpr int Ctrl_Button  = 0;
	static constexpr int Ctrl_Num     = 1;

	Toggles();
	
	virtual Device* CreateDevice() override { return new ToggleDevice(this, mDefs); }

protected:
	virtual bool Read(const ConfigFile::Section& section, Device* device) override;
    virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	virtual std::string Worker_Describe() const override { return "Toggles"; }
};
