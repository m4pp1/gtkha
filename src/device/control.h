#pragma once
#include "common.h"

// Abstract UIControl state representations
// to be manipulated by Device methods
// then communicated to the platform layer control representations (UIDevices)

struct UIControl
{
    bool mVisible;
    bool mEnabled;
};

struct UIButton : UIControl
{
    bool mPressed;
    std::string mLabel;
};

struct UISlider : UIControl
{
    float mValue;

	// only valid for UI_GetState
	float mMin = 0;
    float mMax = 1;
    float mStep = 0.1f; 
};
