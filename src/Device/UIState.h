#pragma once
#include "common.h"
#include "Device/UIControl.h"
#include "Device/DeviceProperty.h"

// UIState contains UIControl of each DeviceProperty of a Device (ie. parallel arrays).
// it is owned by a LiveDevice, which calls methods on it to interact with the Device
struct UIState
{
	UIState(const TDevicePropertyDefArray& defs)
	{
	}

	~UIState()
	{
		for(UIControl* control : mControls)
			delete control;
	}

	// UIControl accessors for Device methods (deprecate?)
	const UIControl& Control(int propID) const
	{
		assert((int)propID < mControls.size());
		UIControl* control = mControls[(int)propID];
		assert(control);
		return *control;
	}

	const UIToggleButton& ToggleButton(int propID) const { return ToToggleButton(Control(propID)); }
	UIToggleButton& ToggleButton(int propID) { return (UIToggleButton&) ((const UIState*)this)->ToggleButton(propID); }

	const UIButton& Button(int propID) const { return ToButton(Control(propID)); }
	UIButton& Button(int propID) { return (UIButton&) ((const UIState*)this)->Button(propID); }

	const UISlider& Slider(int propID) const { return ToSlider(Control(propID)); }
	UISlider& Slider(int propID) { return (UISlider&) ((const UIState*)this)->Slider(propID); }

	const UILabel& Label(int propID) const { return ToLabel(Control(propID)); }
	UILabel& Label(int propID) { return (UILabel&) ((const UIState*)this)->Label(propID); }

	const UISelect& Select(int propID) const { return ToSelect(Control(propID)); }
	UISelect& Select(int propID) { return (UISelect&) ((const UIState*)this)->Select(propID); }

	const UIImage& Image(int propID) const { return ToImage(Control(propID)); }
	UIImage& Image(int propID) { return (UIImage&) ((const UIState*)this)->Image(propID); }

	// since we have a hierarchy of UIControl classes, we need to use pointers
	std::vector<UIControl*> mControls;
	
	// weird packing quirk; i want MPDMain (formerly created in CreatePage_MPD()) to be able to specify custom packing within its parent
	// but i don't want to burden all UIControl's with packing information (this would be doable, ie. move it from UIContainer::Packing)
	// but that would enforce box packing on everything, which seems restrictive and it would mean it's logically possible for different
	// children within a parent to have different packing *types* which definitely isn't valid.
	// i've gone for this compromise, which allows per UIDevice packing rules
	bool mUseExpandPackingInParent = false;
};
