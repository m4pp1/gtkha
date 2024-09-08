#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"
/*
class ToggleDeviceUI : public DeviceUI
{
public:
	ToggleDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;
};

class Toggles : public Reader
{
public:
	static constexpr int Prop_Enabled    = BaseProp_Num + 0;
	static constexpr int Prop_CheckCmd   = BaseProp_Num + 1;
	static constexpr int Prop_EnableCmd  = BaseProp_Num + 2;
	static constexpr int Prop_DisableCmd = BaseProp_Num + 3;
	static constexpr int Prop_Num        = BaseProp_Num + 4;

	static constexpr int Ctrl_Button  = 0;
	static constexpr int Ctrl_Num     = 1;

	Toggles();
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new ToggleDeviceUI(device); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
*/