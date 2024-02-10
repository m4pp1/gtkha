#include "GTK/GTKUIFactory.h"
#include "GTK/GTKUISlider.h"
#include "GTK/GTKUIButton.h"


GtkUIControl* CreateForUIControl(const UIControl* uiControl, const GtkGlobals& globals, int row, int col, int propertyID, bool gutterMode)
{
	GtkUIControl* nativeControl = nullptr;

    switch(uiControl->mType)
    {
    case EControlType::ToggleButton:
        nativeControl = new GtkUIToggleButton(globals, row, col, propertyID, ToButton(*uiControl));
        break;

    case EControlType::Button:
        nativeControl = new GtkUIButton(globals, row, col, propertyID, ToButton(*uiControl));
        break;

    case EControlType::Slider:
        if (gutterMode == false) // TODO: shouldn't be necessary any more, but pi seems to overflow the window without it #nullslider
            nativeControl = new GtkUISlider(globals, row, col, propertyID, ToSlider(*uiControl));
        break;
    }

    return nativeControl;
}
