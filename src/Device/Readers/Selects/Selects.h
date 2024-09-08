#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"

//#define SELECT_HAS_LABEL
/*
class SelectDeviceUI : public DeviceUI
{
public:
	SelectDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;
};

class Selects : public Reader
{
public:
	static constexpr int Max_Options = 4;

	static constexpr int Prop_Selected   = BaseProp_Num + 0;
	static constexpr int Prop_EnumCmd    = BaseProp_Num + 1;
	static constexpr int Prop_SetCmd     = BaseProp_Num + 2;
	static constexpr int Prop_NumOptions = BaseProp_Num + 3;
	static constexpr int Prop_Text0      = BaseProp_Num + 4;
	static constexpr int Prop_ID0        = Prop_Text0 + Max_Options;
	static constexpr int Prop_Num        = Prop_ID0 + Max_Options;

	#ifdef SELECT_HAS_LABEL
	static constexpr int Ctrl_Label   = 0;
	static constexpr int Ctrl_Select  = 1;
	static constexpr int Ctrl_Num     = 2;
	#else
	static constexpr int Ctrl_Select  = 0;
	static constexpr int Ctrl_Num     = 1;
	#endif

	Selects();
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new SelectDeviceUI(device); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
*/