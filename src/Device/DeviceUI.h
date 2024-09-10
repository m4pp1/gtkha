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
		//, mPropertyData(device->mPropertyData)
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
/*
protected:
	void BindDeviceProperty(int devicePropID, PropertyData* uiProperty, const bool biDirectional)
	{
		PropertyData* deviceProperty = &mDevice->Property(devicePropID);

		PropertyBinding::Bind(deviceProperty, uiProperty, biDirectional);
	}

	void CopyAssignedDeviceProperty(int devicePropID, PropertyData* uiProperty)
	{
		const PropertyData* deviceProperty = &mDevice->Property(devicePropID);

		if (deviceProperty->HasBeenAssigned())
			uiProperty->CopyDataFrom(*deviceProperty, false);
	}

	// idk if these remain, but they're helpful for now
	const PropertyData& Property(int propID) const { return mPropertyData[propID]; }
	PropertyData& Property(int propID) { return mPropertyData[propID]; }
*/
protected:
	Device* mDevice;
	//TDevicePropertyDataArray& mPropertyData;
};
