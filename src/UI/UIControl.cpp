#include "UI/UIControl.h"

DEFINE_PROPERTY(UILabel, Label, "label", PropertyDef::EType::String);

DEFINE_PROPERTY(UIButton, Label,       "label",       PropertyDef::EType::String);
DEFINE_PROPERTY(UIButton, LabelSuffix, "labelSuffix", PropertyDef::EType::String);
DEFINE_PROPERTY(UIButton, Icon,        "icon",        PropertyDef::EType::String);

DEFINE_PROPERTY(UIToggleButton, Pressed,  "pressed",  PropertyDef::EType::Bool);

DEFINE_PROPERTY(UISlider, Value,  "value", PropertyDef::EType::Float);
DEFINE_PROPERTY(UISlider, Min,    "min",   PropertyDef::EType::Float);
DEFINE_PROPERTY(UISlider, Max,    "max",   PropertyDef::EType::Float);
DEFINE_PROPERTY(UISlider, Step,   "step",  PropertyDef::EType::Float);
