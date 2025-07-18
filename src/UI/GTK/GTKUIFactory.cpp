#include "UI/GTK/GTKUIFactory.h"
#include "UI/GTK/Controls/GTKUISlider.h"
#include "UI/GTK/Controls/GTKUIButton.h"
#include "UI/GTK/Controls/GTKUILabel.h"
#include "UI/GTK/Controls/GTKUIListbox.h"
#include "UI/GTK/Controls/GTKUISelect.h"
#include "UI/GTK/Controls/GTKUIImage.h"
#include "UI/GTK/Controls/GTKUIContainer.h"
#include "UI/GTK/Controls/GTKUIFrame.h"
#include "UI/GTK/Controls/GTKUISeparator.h"
#ifdef USE_WEBKIT
#include "UI/GTK/Controls/GTKUIWebView.h"
#endif

class GtkUIFactory : public UIFactory
{
public:
	GtkUIFactory()
		: UIFactory()
	{
	}

	virtual void SetState(const UIFactory::State& state) override
	{
		mGlobals = (const GtkUIFactoryState&)state;
	}

	// possibly we rework parameters into a hierarchy of setup structs to avoid duplication of them in implementations
	virtual UILabel* CreateLabel(UILabel::EEllipsize ellipsize = UILabel::EEllipsize::None, bool justifyCentre = false) override
	{
		UILabel* control = new UILabel;
		GtkUILabel* native = new GtkUILabel(mGlobals, *control, ellipsize, justifyCentre);
		SetupControl(control, native);
		return control;
	}
	virtual UIButton* CreateButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) override
	{
		UIButton* control = new UIButton;
		GtkUIButton* native = new GtkUIButton(mGlobals, *control, childType, initial);
		SetupControl(control, native);
		return control;
	}
	virtual UIToggleButton* CreateToggleButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) override
	{
		UIToggleButton* control = new UIToggleButton;
		GtkUIToggleButton* native = new GtkUIToggleButton(mGlobals, *control, childType, initial);
		SetupControl(control, native);
		return control;
	}
	virtual UISlider* CreateSlider(const bool drawValue = true) override
	{
		UISlider* control = new UISlider;
		GtkUISlider* native = new GtkUISlider(mGlobals, *control, drawValue);
		SetupControl(control, native);
		return control;
	}
	virtual UIListbox* CreateListbox() override
	{
		UIListbox* control = new UIListbox;
		GtkUIListbox* native = new GtkUIListbox(mGlobals, *control);
		SetupControl(control, native);
		return control;
	}
	virtual UISelect* CreateSelect() override
	{
		UISelect* control = new UISelect();
		GtkUISelect* native = new GtkUISelect(mGlobals, *control);
		SetupControl(control, native);
		return control;
	}
	virtual UIImage* CreateImage() override
	{
		UIImage* control = new UIImage();
		GtkUIImage* native = new GtkUIImage(mGlobals, *control);
		SetupControl(control, native);
		return control;
	}
	virtual UIBoxContainer* CreateBoxContainer(EOrientation orientation, const UIBoxContainer::Setup* setup) override
	{
		UIBoxContainer* control = new UIBoxContainer(orientation);
		GtkUIBoxContainer* native = new GtkUIBoxContainer(mGlobals, *control, setup);
		SetupControl(control, native);
		return control;
	}
	virtual UIGridContainer* CreateGridContainer(const UIGridContainer::Setup* setup) override
	{
		UIGridContainer* control = new UIGridContainer;
		GtkUIGridContainer* native = new GtkUIGridContainer(mGlobals, *control, setup);
		SetupControl(control, native);
		return control;
	}
	virtual UIStackContainer* CreateStackContainer(const UIStackContainer::Setup* setup) override
	{
		UIStackContainer* control = new UIStackContainer;
		GtkUIStackContainer* native = new GtkUIStackContainer(mGlobals, *control, setup);
		SetupControl(control, native);
		return control;
	}
	virtual UIFrame* CreateFrame(const UIFrame::Setup* setup) override
	{
		UIFrame* control = new UIFrame;
		GtkUIFrame* native = new GtkUIFrame(mGlobals, *control, setup);
		SetupControl(control, native);
		return control;
	}
	virtual UISeparator* CreateSeparator(EOrientation orientation) override
	{
		UISeparator* control = new UISeparator;
		GtkUISeparator* native = new GtkUISeparator(mGlobals, *control, orientation);
		SetupControl(control, native);
		return control;
	}
	#ifdef USE_WEBKIT
	virtual UIWebView* CreateWebView() override
	{
		UIWebView* control = new UIWebView;
		GtkUIWebView* native = new GtkUIWebView(mGlobals, *control);
		SetupControl(control, native);
		return control;
	}
	#endif

	virtual void ContainerApply(UIBoxContainer& container, const UIBoxContainer::Setup& setup)
	{
		GtkUIBoxContainer* native = (GtkUIBoxContainer*)container.mImpl;
		native->ContainerApply(container, setup);
	}
	virtual void ContainerApply(UIGridContainer& container, const UIGridContainer::Setup& setup)
	{
		GtkUIGridContainer* native = (GtkUIGridContainer*)container.mImpl;
		native->ContainerApply(container, setup);
	}
	virtual void ContainerApply(UIStackContainer& container, const UIStackContainer::Setup& setup)
	{
		GtkUIStackContainer* native = (GtkUIStackContainer*)container.mImpl;
		native->ContainerApply(container, setup);
	}

private:
	void SetupControl(UIControl* control, GtkUIControl* native)    
	{
		// now the widget has definitely been created (isn't the case in the base constructor), we can apply some common properties
		// - we could probably do this with a PostCreate() virtual, or similar
		// - or the derived ctor could create the widget inline and pass it up to the base ctor
		if (const CallbackData* callbackData = GetCallbackData())
		{
			native->SetCallbackData(control, *callbackData);
		
			native->ConnectSignals(&native->mCallbackData);
		}

		control->mImpl = native;

		if (mControlCreatedHandler)
			mControlCreatedHandler->ControlCreated(control);
	}

private:
	GtkUIFactoryState mGlobals;
};

UIFactory* CreateGtkUIFactory()
{
	return new GtkUIFactory;
}
