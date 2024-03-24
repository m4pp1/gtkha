#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"

class SeparatorDeviceUI : public DeviceUI
{
public:
	SeparatorDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override {}
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override { assert(false); }
};

class Separators : public Reader
{
public:
	static constexpr int Prop_Orient   = 0;
	static constexpr int Prop_Num      = 1;

	static constexpr int Ctrl_Separator= 0;
	static constexpr int Ctrl_Num      = 1;

	Separators();
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new SeparatorDeviceUI(device); }

protected:
	virtual bool Read(const ConfigFile::Section& section, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override {}

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override { return true; }
	virtual std::string Worker_Describe() const override { return "Separators"; }
};
