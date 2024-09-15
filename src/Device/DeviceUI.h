#pragma once
#include "common.h"
#include "Device/Device.h"
#include "UI/UIFactory.h"
#include "Property/PropertyBinding.h"

// UI associated with a Device: deliberately not a part of the Device interface itself
class DeviceUI
{
public:
	DeviceUI(Device* device)
		: mDevice(device)
	{
	}
	virtual ~DeviceUI() {}

	//
	// synchronous fetch/update ui state
	// for updates
	// - current ui state is passed in
	// - you update device state
	// - then change anything in ui state which needs updating
	//
	
	virtual void LogDescription() const {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) = 0;
	virtual void GetUIState(UIState& uiState) const = 0;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) = 0;

protected:
	Device* mDevice;
};
