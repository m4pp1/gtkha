#pragma once
#include "common.h"
#include "Device/BaseClasses/Device.h"
#include "UI/UIFactory.h"
#include "Property/PropertyBinding.h"

// UI associated with a Device: deliberately not a part of the Device interface itself
// - Since everything is UI related, all calls are on the main thread
class DeviceUI
{
public:
	DeviceUI(Device* device, UIFactory* uiFactory)
		: mDevice(device)
	{
	}

	virtual ~DeviceUI()
	{
		for(UIControl* control : mControls)
			delete control;
	}

	// To avoid all UIControls needing to store packing information, it's instead stored in each UIContainer::Child.
	// This means things like MPDMain and MPDChooser, that have a single root container which should fill their parents area
	// need a mechanism of expressing their 'expand packing' requirement.
	virtual bool ShouldFillParent() const { return false; }

	// Copy Device Properties to UIControl properties
	// A verbose implementation will assume
	// - State of all UIControls is retained, so it's assumed to still be initialized
	// - You read properties from your (approriately casted) mDevice and update UIControl state as required
	// In practice
	// - This can be generally done automatically through Bindings
	virtual void CopyDeviceStateToUIControls() const = 0;

	// UIControl callback from a UI event
	// - Generally these change a Property of our Device directly
	// - We also get the opportunity to modify a DeviceMessage,
	//   which will be sent to the DeviceFactory owning our Device
	//   to update the physical device (eg. call 'curl' or similar)
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) = 0;

protected:
	// UIControls should be added using this during our constructor
	void AddControl(UIControl* control) { mControls.push_back(control); }

	friend class LiveDevice;
	std::vector<UIControl*> mControls;

	Device* mDevice;
};
