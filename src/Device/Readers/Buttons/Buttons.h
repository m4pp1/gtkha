#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"

/*class ButtonDeviceUI : public DeviceUI
{
public:
	ButtonDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;
};

class Buttons : public Reader
{
public:
	static constexpr int Prop_LabelSuffix = BaseProp_Num + 0;
	static constexpr int Prop_Enabled     = BaseProp_Num + 1;
	static constexpr int Prop_ClickCmd    = BaseProp_Num + 2;
	static constexpr int Prop_Num         = BaseProp_Num + 3;

	static constexpr int Ctrl_Button   = 0;
	static constexpr int Ctrl_Num      = 1;

	Buttons();
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new ButtonDeviceUI(device); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};*/
