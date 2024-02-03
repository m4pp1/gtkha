#pragma once
#include "common.h"

// Abstract UIControl state representations
// to be manipulated by Device methods
// then communicated to the platform layer control representations (UIDevices)

enum class EControlType
{
    Button,
    Slider,
};

struct UIControl
{
    UIControl(EControlType type) : mType(type), mID(-1) {}
    EControlType mType;
    int mID;

    bool mVisible = true;
    bool mEnabled = true; // interactive
};

struct UIButton : UIControl
{
    UIButton() : UIControl(EControlType::Button) {}

    bool mPressed = false;
    std::string mLabel;
};

struct UISlider : UIControl
{
    UISlider() : UIControl(EControlType::Slider) {}

    float mValue = 0;

	// only valid for UI_GetState
	float mMin = 0;
    float mMax = 1;
    float mStep = 0.1f; 
};

// declare these helpers afterwards to reduce duplicated code in GtkUIControl derived clases
// note they aren't members, which avoids some of the const shenanigans
inline UIButton& ToButton(const UIControl& control)
{
    assert(control.mType == EControlType::Button);
    return (UIButton&)control;
}

inline UISlider& ToSlider(const UIControl& control)
{
    assert(control.mType == EControlType::Slider);
    return (UISlider&)control;
}
