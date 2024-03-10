#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/BasicDeviceUI.h"

class SliderDeviceUI : public DeviceUI
{
public:
	SliderDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class Sliders : public Reader
{
public:
    static constexpr int Prop_Dummy      = 0; // TODO: i think i've assumed 1:1 controls:properties
	static constexpr int Prop_Value      = 1;
	static constexpr int Prop_GetCmd     = 2;
	static constexpr int Prop_SetCmd     = 3;
	static constexpr int Prop_Num        = 4;

	static constexpr int Ctrl_Label   = 0;
	static constexpr int Ctrl_Slider  = 1;
	static constexpr int Ctrl_Num     = 2;

	Sliders();
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new SliderDeviceUI(device); }
	
protected:
	virtual bool Read(const ConfigFile::Section& section, Device* device) override;
    virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	virtual std::string Worker_Describe() const override { return "Sliders"; }
};
