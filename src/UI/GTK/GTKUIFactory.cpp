#include "UI/GTK/GTKUIFactory.h"
#include "UI/GTK/Controls/GTKUISlider.h"
#include "UI/GTK/Controls/GTKUIButton.h"
#include "UI/GTK/Controls/GTKUILabel.h"
#include "UI/GTK/Controls/GTKUISelect.h"
#include "UI/GTK/Controls/GTKUIImage.h"
#include "UI/GTK/Controls/GTKUIContainer.h"

class GtkUIFactory : public UIFactory
{
public:
	GtkUIFactory()
        : UIFactory()
    {
    }

	virtual void SetState(const UIFactoryState* FactoryState) override
    {
        mGlobals = (GtkUIFactoryState*)FactoryState;
    }

	// possibly we rework parameters into a hierarchy of setup structs to avoid duplication of them in implementations
	virtual UILabel* CreateLabel(UILabel::EEllipsize ellipsize = UILabel::EEllipsize::None) override
    {
        UILabel* control = new UILabel(ellipsize);
        GtkUILabel* native = new GtkUILabel(*mGlobals, *control);
        SetupControl(control, native);
        return control;
    }
	virtual UIButton* CreateButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) override
    {
        UIButton* control = new UIButton(childType, initial);
        GtkUIButton* native = new GtkUIButton(*mGlobals, *control);
        SetupControl(control, native);
        return control;
    }
	virtual UIToggleButton* CreateToggleButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) override
    {
        UIToggleButton* control = new UIToggleButton(childType, initial);
        GtkUIToggleButton* native = new GtkUIToggleButton(*mGlobals, *control);
        SetupControl(control, native);
        return control;
    }
	virtual UISlider* CreateSlider(const bool drawValue = true) override
    {
        UISlider* control = new UISlider(drawValue);
        GtkUISlider* native = new GtkUISlider(*mGlobals, *control);
        SetupControl(control, native);
        return control;
    }
	virtual UISelect* CreateSelect() override
    {
        UISelect* control = new UISelect();
        GtkUISelect* native = new GtkUISelect(*mGlobals, *control);
        SetupControl(control, native);
        return control;
    }
	virtual UIImage* CreateImage() override
    {
        UIImage* control = new UIImage();
        GtkUIImage* native = new GtkUIImage(*mGlobals, *control);
        SetupControl(control, native);
        return control;
    }
	virtual UIBoxContainer* CreateBoxContainer(UIBoxContainer::EOrientation orientation, int spacing = 0) override
    {
        UIBoxContainer* control = new UIBoxContainer(orientation, spacing);
        GtkUIBoxContainer* native = new GtkUIBoxContainer(*mGlobals, *control);
        SetupControl(control, native);
        return control;
    }

private:
    void SetupControl(UIControl* control, GtkUIControl* native)    
    {
        // now the widget has definitely been created (isn't the case in the base constructor), we can apply some common properties
        // - we could probably do this with a PostCreate() virtual, or similar
        // - or the derived ctor could create the widget inline and pass it up to the base ctor
        native->AttachSignals(&native->mCallbackData);

        GtkWidget* widget = native->GetWidget();
        static_assert(UIControl::Auto == -1); // sanity check Auto maps to gtk's auto-size
        if (control->mSizeX != -1 || control->mSizeY != -1) // calling the function at all seems to have some layout consequences (eg. for grids)
            gtk_widget_set_size_request(widget, control->mSizeX, control->mSizeY);

        control->mImpl = native;
    }

private:
    GtkUIFactoryState* mGlobals;
};

UIFactory* CreateGtkUIFactory()
{
    return new GtkUIFactory;
}
