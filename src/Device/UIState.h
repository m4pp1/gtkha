#pragma once
#include "common.h"
#include "Device/UIControl.h"
#include "Device/DeviceProperty.h"

// UIState contains UIControl of each DeviceProperty of a Device (ie. parallel arrays).
// it is owned by a UIDevice, which calls methods on it to interact with the Device
struct UIState
{
	UIState(const TDevicePropertyDefArray& defs)
	{
		#if 0 // enforced 1:1 mapping of defs to properties to controls isn't sensible
		for(const DevicePropertyDef& def : defs)
		{
			UIControl* control = CreateControlForProperty(def);
			mControls.push_back(control);
		}
		#endif
	}

	~UIState()
	{
		for(UIControl* control : mControls)
			delete control;
	}

	UIControl* CreateControlForProperty(const DevicePropertyDef& def)
	{
		switch(def.GetType())
		{
		case DevicePropertyDef::EType::Bool:
			return new UIButton;
		case DevicePropertyDef::EType::Float:
			return new UISlider;
		}
		assert(false);
		return nullptr;
	}

	// UIControl accessors for Device methods (deprecate?)
	const UIControl& GetControl(int propID) const
	{
		assert((int)propID < mControls.size());
		UIControl* control = mControls[(int)propID];
		assert(control);
		return *control;
	}

	const UIButton& GetButton(int propID) const
	{
		const UIControl& control = GetControl(propID);
		assert(control.mType == EControlType::Button);
		return (const UIButton&)control;
	}
	UIButton& GetButton(int propID) { return (UIButton&) ((const UIState*)this)->GetButton(propID); }

	const UISlider& GetSlider(int propID) const
	{
		const UIControl& control = GetControl(propID);
		assert(control.mType == EControlType::Slider);
		return (const UISlider&)control;
	}
	UISlider& GetSlider(int propID) { return (UISlider&) ((const UIState*)this)->GetSlider(propID); }

	// since we have a hierarchy of UIControl classes, we need to use pointers
	std::vector<UIControl*> mControls;
};
