#pragma once
#include "common.h"

typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable

// Abstract UIControl state representations
// to be manipulated by Device methods
// then communicated to the platform layer control representations (LiveDevices)

enum class EControlType
{
    Label,
    Button,
    ToggleButton,
    Slider,
    Select,
    Image,
};

struct UIControl
{
    UIControl(EControlType type) : mType(type) {}
    virtual ~UIControl() {}
    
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
    enum class EChildType
    {
        Text,
        Icon,
    };

    UIButton(EChildType childType = EChildType::Text, const char* initial = nullptr)
        : UIControl(EControlType::Button)
        , mChildType(childType) 
    {
        if (initial)
        {
            switch(childType)
            {
            case EChildType::Text: mLabel = initial; break;
            case EChildType::Icon: mIcon = initial; break;
            }
        }
    }

    EChildType mChildType;
    std::string mLabel; // EChildType::Text
    std::string mIcon;  // EChildType::Icon
};

struct UIToggleButton : UIButton
{
    UIToggleButton(EChildType childType = EChildType::Text, const char* initial = nullptr) 
        : UIButton(childType, initial)
    {
        mType = EControlType::ToggleButton;
    }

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

struct UISelect : UIControl
{
    UISelect() : UIControl(EControlType::Select) {}

    int mSelected = -1;
    struct Pair
    {
        std::string mID;
        std::string mText;
    };
    std::vector<Pair> mOptions;
};

struct UIImage : UIControl
{
    UIImage() : UIControl(EControlType::Image) {}

    GdkPixbuf* mPixBuf = nullptr; // TODO: #pixbuf obviously not very portable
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

inline UISelect& ToSelect(const UIControl& control)
{
    assert(control.mType == EControlType::Select);
    return (UISelect&)control;
}

inline UIImage& ToImage(const UIControl& control)
{
    assert(control.mType == EControlType::Image);
    return (UIImage&)control;
}
