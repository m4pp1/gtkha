#include "UI/UIControl.h"

DEFINE_PROPERTY(UIControl,  SizeX, "sizex", UIControl::Auto);
DEFINE_PROPERTY(UIControl,  SizeY, "sizey", UIControl::Auto);

DEFINE_PROPERTY(UILabel,  Label, "label", "");

DEFINE_PROPERTY(UIButton, Label,       "label",       "");
DEFINE_PROPERTY(UIButton, LabelSuffix, "labelSuffix", "");
DEFINE_PROPERTY(UIButton, Icon,        "icon",        "");

DEFINE_PROPERTY(UIToggleButton, Pressed,  "pressed",  false);

DEFINE_PROPERTY(UISlider, Value,  "value", 0.0f);
DEFINE_PROPERTY(UISlider, Min,    "min",   0.0f);
DEFINE_PROPERTY(UISlider, Max,    "max",   1.0f);
DEFINE_PROPERTY(UISlider, Step,   "step",  0.1f);
