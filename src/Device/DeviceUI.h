#pragma once
#include "common.h"
#include "Device/Device.h"
#include "UI/UIFactory.h"
#include "Property/PropertyBinding.h"

// UI associated with a Device: deliberately not a part of the Device interface itself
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

	//
	// synchronous fetch/update ui state
	// for updates
	// - current ui state is passed in
	// - you update device state
	// - then change anything in ui state which needs updating
	//
	
	// [retaining legacy comment from 'bool UIState:mUseExpandPackingInParent']:
	// weird packing quirk; i want MPDMain (formerly created in CreatePage_MPD()) to be able to specify custom packing within its parent
	// but i don't want to burden all UIControl's with packing information (this would be doable, ie. move it from UIContainer::Packing)
	// but that would enforce box packing on everything, which seems restrictive and it would mean it's logically possible for different
	// children within a parent to have different packing *types* which definitely isn't valid.
	// i've gone for this compromise, which allows per UIDevice packing rules
	virtual bool UseExpandPackingInParent() const { return false; }

	// Copy Device Properties to UIControl properties
	// - Quite a lot of this can be done automatically through bindings
	virtual void CopyDeviceStateToUIControls() const = 0;

	// UIControl callback from a UI event
	// - Generally these change a Property of our Device directly
	// - We also get the opportunity to modify a DeviceMessage,
	//   which will be sent to the DeviceFactory owning the Device
	//   to update the physical device (eg. call 'curl' or similar)
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, /*UIState& uiState, */DeviceMessage& message) = 0;

	// TODO: hopefully we can remove these
	const std::vector<UIControl*>& GetControls() const { return mControls; }
	std::vector<UIControl*>& GetControls() { return mControls; }
	bool ContainsControl(UIControl* control) const
	{
		return std::find(mControls.begin(), mControls.end(), control) != mControls.end();
	}

protected:
	// UIControls should be added during the constructor
	void AddControl(UIControl* control) { mControls.push_back(control); }
	std::vector<UIControl*> mControls;

	Device* mDevice;
};
