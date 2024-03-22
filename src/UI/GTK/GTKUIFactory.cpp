#include "UI/GTK/GTKUIFactory.h"
#include "UI/GTK/GTKUISlider.h"
#include "UI/GTK/GTKUIButton.h"
#include "UI/GTK/GTKUILabel.h"
#include "UI/GTK/GTKUISelect.h"
#include "UI/GTK/GTKUIImage.h"
#include "UI/GTK/GTKUIContainer.h"

GtkUIControl* CreateForUIControl(const UIControl* uiControl, const GtkGlobals& globals, int propertyID)
{
	GtkUIControl* nativeControl = nullptr;

    switch(uiControl->mType)
    {
    case EControlType::Label:
        nativeControl = new GtkUILabel(globals, propertyID, UIState::ToLabel(*uiControl));
        break;

    case EControlType::ToggleButton:
        nativeControl = new GtkUIToggleButton(globals, propertyID, UIState::ToButton(*uiControl));
        break;

    case EControlType::Button:
        nativeControl = new GtkUIButton(globals, propertyID, UIState::ToButton(*uiControl));
        break;

    case EControlType::Slider:
        nativeControl = new GtkUISlider(globals, propertyID, UIState::ToSlider(*uiControl));
        break;

    case EControlType::Select:
        nativeControl = new GtkUISelect(globals, propertyID, UIState::ToSelect(*uiControl));
        break;

    case EControlType::Image:
        nativeControl = new GtkUIImage(globals, propertyID, UIState::ToImage(*uiControl));
        break;

    case EControlType::BoxContainer:
        nativeControl = new GtkUIBoxContainer(globals, propertyID, UIState::ToBoxContainer(*uiControl));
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

class GtkUIFactory : public UIFactory
{
public:
	GtkUIFactory()
        : UIFactory()
    {
    }

	// possibly we rework parameters into a hierarchy of setup structs to avoid duplication of them in implementations
	virtual UILabel* CreateLabel(UILabel::EEllipsize ellipsize = UILabel::EEllipsize::None)
    {
        return new UILabel(ellipsize);
    }
	virtual UIButton* CreateButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr)
    {
        return new UIButton(childType, initial);
    }
	virtual UIToggleButton* CreateToggleButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr)
    {
        return new UIToggleButton(childType, initial);
    }
	virtual UISlider* CreateSlider(const bool drawValue = true)
    {
        return new UISlider(drawValue);
    }
	virtual UISelect* CreateSelect()
    {
        return new UISelect;
    }
	virtual UIImage* CreateImage()
    {
        return new UIImage;
    }
	virtual UIBoxContainer* CreateBoxContainer(UIBoxContainer::EOrientation orientation, int spacing = 0)
    {
        return new UIBoxContainer(orientation, spacing);
    }
};

UIFactory* CreateGtkUIFactory()
{
    return new GtkUIFactory;
}
