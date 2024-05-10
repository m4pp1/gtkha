#include "UI/UIControl.h"

DEFINE_PROPERTY(UILabel, Label, "label", PropertyDef::EType::String);

DEFINE_PROPERTY(UIButton, Label, "label", PropertyDef::EType::String);
DEFINE_PROPERTY(UIButton, Icon,  "icon",  PropertyDef::EType::String);

DEFINE_PROPERTY(UIToggleButton, Pressed,  "pressed",  PropertyDef::EType::Bool);
