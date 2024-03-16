#include "GTK/GTKUIFactory.h"
#include "GTK/GTKUISlider.h"
#include "GTK/GTKUIButton.h"
#include "GTK/GTKUILabel.h"
#include "GTK/GTKUISelect.h"
#include "GTK/GTKUIImage.h"
#include "GTK/GTKUIContainer.h"

GtkUIControl* CreateForUIControl(const UIControl* uiControl, const GtkGlobals& globals, int propertyID, bool gutterMode)
{
	GtkUIControl* nativeControl = nullptr;

    switch(uiControl->mType)
    {
    case EControlType::Label:
        nativeControl = new GtkUILabel(globals, propertyID, ToLabel(*uiControl));
        break;

    case EControlType::ToggleButton:
        nativeControl = new GtkUIToggleButton(globals, propertyID, ToButton(*uiControl));
        break;

    case EControlType::Button:
        nativeControl = new GtkUIButton(globals, propertyID, ToButton(*uiControl));
        break;

    case EControlType::Slider:
        if (gutterMode == false) // TODO: shouldn't be necessary any more, but pi seems to overflow the window without it #nullslider
            nativeControl = new GtkUISlider(globals, propertyID, ToSlider(*uiControl));
        break;

    case EControlType::Select:
        nativeControl = new GtkUISelect(globals, propertyID, ToSelect(*uiControl));
        break;

    case EControlType::Image:
        nativeControl = new GtkUIImage(globals, propertyID, ToImage(*uiControl));
        break;

    case EControlType::BoxContainer:
        nativeControl = new GtkUIBoxContainer(globals, propertyID, ToBoxContainer(*uiControl));
        break;
    }

    return nativeControl;
}
