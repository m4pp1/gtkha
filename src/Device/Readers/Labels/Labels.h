#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"
/*
class LabelDeviceUI : public DeviceUI
{
public:
	LabelDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;
};

class Labels : public Reader
{
public:
	static constexpr int Prop_Text     = BaseProp_Num + 0; // normally using 'label' would suffice, but we change it, which isn't supported
	static constexpr int Prop_Width    = BaseProp_Num + 1;
	static constexpr int Prop_GetCmd   = BaseProp_Num + 2;
	static constexpr int Prop_Num      = BaseProp_Num + 3;

	static constexpr int Ctrl_Label   = 0;
	static constexpr int Ctrl_Num      = 1;

	Labels();
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new LabelDeviceUI(device); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;
	virtual bool NeedsSyncUpdate() override { return true; }

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
*/