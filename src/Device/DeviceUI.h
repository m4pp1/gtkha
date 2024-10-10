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
	
	virtual void LogDescription() const {}

	virtual void CreateUIControls(UIFactory* factory/*, UIState& uiState*/) = 0; // TODO: move implementation to ctor
	// [retaining legacy comment from 'bool UIState:mUseExpandPackingInParent']:
	// weird packing quirk; i want MPDMain (formerly created in CreatePage_MPD()) to be able to specify custom packing within its parent
	// but i don't want to burden all UIControl's with packing information (this would be doable, ie. move it from UIContainer::Packing)
	// but that would enforce box packing on everything, which seems restrictive and it would mean it's logically possible for different
	// children within a parent to have different packing *types* which definitely isn't valid.
	// i've gone for this compromise, which allows per UIDevice packing rules
	virtual bool UseExpandPackingInParent() const { return false; }

	virtual void GetUIState() const = 0; // TODO: rename to something like 'update (ui state) from device'
	virtual void UIStateChanged(UIControl* control, /*UIState& uiState, */DeviceMessage& message) = 0; // TODO: rename to 'ui state changed, update device (and queue message to call curl etc)'

	// TODO: hopefully we can remove these
	const std::vector<UIControl*>& GetControls() const { return mControls; }
	std::vector<UIControl*>& GetControls() { return mControls; }

protected:
	void AddControl(UIControl* control) { mControls.push_back(control); }
	std::vector<UIControl*> mControls;

	Device* mDevice;
};
