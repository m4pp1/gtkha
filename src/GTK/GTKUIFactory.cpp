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
    }

    // now the widget has definitely been created (isn't the case in the base constructor), we can apply some common properties
    // - we could probably do this with a PostCreate() virtual, or similar
    // - or the derived ctor could create the widget inline and pass it up to the base ctor
    GtkWidget* widget = nativeControl->GetWidget();
    static_assert(UIControl::Auto == -1); // sanity check Auto maps to gtk's auto-size
    if (uiControl->mSizeX != -1 || uiControl->mSizeY != -1) // calling the function at all seems to have some layout consequences (eg. for grids)
	    gtk_widget_set_size_request(widget, uiControl->mSizeX, uiControl->mSizeY);

    return nativeControl;
}
