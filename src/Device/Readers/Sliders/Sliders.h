#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"
/*
class SliderDeviceUI : public DeviceUI
{
public:
	SliderDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;
};

class Sliders : public Reader
{
public:
	static constexpr int Prop_Value      = BaseProp_Num + 0;
	static constexpr int Prop_GetCmd     = BaseProp_Num + 1;
	static constexpr int Prop_SetCmd     = BaseProp_Num + 2;
	static constexpr int Prop_Num        = BaseProp_Num + 3;

	static constexpr int Ctrl_Label   = 0;
	static constexpr int Ctrl_Slider  = 1;
	static constexpr int Ctrl_Num     = 2;

	Sliders();
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new SliderDeviceUI(device); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
*/