#pragma once
#include "common.h"
#include "UI/UIControl.h"

// UIState contains numerous UIControls, populated from contents of DeviceProperty of a Device.
// it is owned by a LiveDevice, which calls methods on it to interact with the Device
struct UIState
{
	UIState()
	{
	}

	~UIState()
	{
		for(UIControl* control : mControls)
			delete control;
	}
#if 1
	// See #ControlType
	// we'll keep these; the typesafe casts
	// we don't need any of the methods to refer to things by index in mControls[] though afaics
	// also there's no real need for these methods to exist here, but they're helpful /somewhere/

	#define DEFINE_CONTROL_FIDDLY(CONTROL_CLASS, CONTROL_TYPE, METHOD_NAME) \
		/* eg. static const UIButton& ToButton(const UIControl& control) */ \
		static const CONTROL_CLASS& To##METHOD_NAME(const UIControl& control) \
		{ \
			assert(control.IsA(EControlType::CONTROL_TYPE)); \
			return (const CONTROL_CLASS&)control; \
		} \
		/* eg. static UIButton& ToButton(UIControl& control) */ \
		static CONTROL_CLASS& To##METHOD_NAME(UIControl& control) \
		{ \
			assert(control.IsA(EControlType::CONTROL_TYPE)); \
			return (CONTROL_CLASS&)control; \
		}

	#define DEFINE_CONTROL(X) DEFINE_CONTROL_FIDDLY(UI##X, X, X)

		DEFINE_CONTROL(ToggleButton)
		DEFINE_CONTROL(Button)
		DEFINE_CONTROL(Slider)
		DEFINE_CONTROL(Label)
		DEFINE_CONTROL(Select)
		DEFINE_CONTROL(Image)
		DEFINE_CONTROL(BoxContainer)

	#undef DEFINE_CONTROL
	#undef DEFINE_CONTROL_FIDDLY
#else
	// UIControl accessors for DeviceUI methods
	const UIControl& Control(int controlID) const
	{
		assert(controlID < mControls.size());
		UIControl* control = mControls[controlID];
		assert(control);
		return *control;
	}

	// eg. DEFINE_CONTROL_FIDDLY(UIToggleButton, ToggleButton, ToggleButton)
	#define DEFINE_CONTROL_FIDDLY(CONTROL_CLASS, CONTROL_TYPE, METHOD_NAME) \
		/* eg. static const UIButton& ToButton(const UIControl& control) */ \
		static const CONTROL_CLASS& To##METHOD_NAME(const UIControl& control) \
		{ \
			assert(control.IsA(EControlType::CONTROL_TYPE)); \
			return (const CONTROL_CLASS&)control; \
		} \
		/* eg. static UIButton& ToButton(UIControl& control) */ \
		static CONTROL_CLASS& To##METHOD_NAME(UIControl& control) \
		{ \
			assert(control.IsA(EControlType::CONTROL_TYPE)); \
			return (CONTROL_CLASS&)control; \
		} \
		/* eg. const UIButton& Button(int controlID) const */ \
		const CONTROL_CLASS& METHOD_NAME(int controlID) const \
		{ \
			const UIControl& baseControl = Control(controlID); \
			const CONTROL_CLASS& control = To##METHOD_NAME(baseControl); \
			return (CONTROL_CLASS&)control; \
		} \
		/* eg. UIButton& Button(int controlID) */ \
		CONTROL_CLASS& METHOD_NAME(int controlID) \
		{ \
			const UIState* ConstThis = (const UIState*)this; \
			const CONTROL_CLASS& ConstControl = ConstThis->METHOD_NAME(controlID); \
			return const_cast<CONTROL_CLASS&>(ConstControl); \
		}
	#define DEFINE_CONTROL(X) DEFINE_CONTROL_FIDDLY(UI##X, X, X)

		DEFINE_CONTROL(ToggleButton)
		DEFINE_CONTROL(Button)
		DEFINE_CONTROL(Slider)
		DEFINE_CONTROL(Label)
		DEFINE_CONTROL(Select)
		DEFINE_CONTROL(Image)
		DEFINE_CONTROL(BoxContainer)

	#undef DEFINE_CONTROL
	#undef DEFINE_CONTROL_FIDDLY
#endif
	// since we have a hierarchy of UIControl classes, we need to use pointers
	std::vector<UIControl*> mControls;
	
	// weird packing quirk; i want MPDMain (formerly created in CreatePage_MPD()) to be able to specify custom packing within its parent
	// but i don't want to burden all UIControl's with packing information (this would be doable, ie. move it from UIContainer::Packing)
	// but that would enforce box packing on everything, which seems restrictive and it would mean it's logically possible for different
	// children within a parent to have different packing *types* which definitely isn't valid.
	// i've gone for this compromise, which allows per UIDevice packing rules
	bool mUseExpandPackingInParent = false;
};
