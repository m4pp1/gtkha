#pragma once
#include "common.h"

// Abstract UIControl state representations
// to be manipulated by Device methods
// then communicated to the platform layer control representations (LiveDevices)

enum class EControlType
{
    Label,
    Button,
    ToggleButton,
    Slider,
};

struct UIControl
{
    UIControl(EControlType type) : mType(type) {}
    EControlType mType;

    bool mVisible = true;
    bool mEnabled = true; // interactive
};

struct UILabel : UIControl
{
    UILabel() : UIControl(EControlType::Label) {}

    std::string mLabel;
};

struct UIButton : UIControl
{
    UIButton() : UIControl(EControlType::Button) {}

    std::string mLabel;
};

struct UIToggleButton : UIButton
{
    UIToggleButton() : UIButton() { mType = EControlType::ToggleButton; }

    bool mPressed = false;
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
inline UILabel& ToLabel(const UIControl& control)
{
    assert(control.mType == EControlType::Label);
    return (UILabel&)control;
}

inline UIButton& ToButton(const UIControl& control)
{
    assert(control.mType == EControlType::Button || control.mType == EControlType::ToggleButton);
    return (UIButton&)control;
}

inline UIToggleButton& ToToggleButton(const UIControl& control)
{
    assert(control.mType == EControlType::ToggleButton);
    return (UIToggleButton&)control;
}

inline UISlider& ToSlider(const UIControl& control)
{
    assert(control.mType == EControlType::Slider);
    return (UISlider&)control;
}
