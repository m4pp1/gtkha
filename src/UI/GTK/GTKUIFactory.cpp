#include "UI/GTK/GTKUIFactory.h"
#include "UI/GTK/Controls/GTKUISlider.h"
#include "UI/GTK/Controls/GTKUIButton.h"
#include "UI/GTK/Controls/GTKUILabel.h"
#include "UI/GTK/Controls/GTKUIListbox.h"
#include "UI/GTK/Controls/GTKUISelect.h"
#include "UI/GTK/Controls/GTKUIImage.h"
#include "UI/GTK/Controls/Container/GTKUIBoxContainer.h"
#include "UI/GTK/Controls/Container/GTKUIGridContainer.h"
#include "UI/GTK/Controls/Container/GTKUIStackContainer.h"
#include "UI/GTK/Controls/Container/GTKUIFrameContainer.h"
#include "UI/GTK/Controls/Container/GTKUIScrollableContainer.h"
#include "UI/GTK/Controls/GTKUISeparator.h"
#ifdef USE_WEBKIT
#include "UI/GTK/Controls/GTKUIWebView.h"
#endif
#include "UI/GTK/Controls/GTKUIProgressBar.h"
#include "UI/GTK/Controls/GTKUITreeView.h"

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
	virtual UILabel* CreateLabel(UILabel::EEllipsize ellipsize = UILabel::EEllipsize::None, EAlignment justify = EAlignment::Left, const char* pangoFontDescription = nullptr) override
	{
		UILabel* control = new UILabel;
		GtkUILabel* native = new GtkUILabel(mGlobals, *control, ellipsize, justify, pangoFontDescription);
		SetupControl(control, native);
		return control;
	}
	virtual UIButton* CreateButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) override
	{
		UIButton* control = new UIButton;
		GtkWidget* button = gtk_button_new();
		GtkUIButton* native = new GtkUIButton(mGlobals, *control, button, childType, initial);
		SetupControl(control, native);
		return control;
	}
	virtual UIToggleButton* CreateToggleButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) override
	{
		UIToggleButton* control = new UIToggleButton;
		GtkWidget* button = gtk_toggle_button_new();
		GtkUIToggleButton* native = new GtkUIToggleButton(mGlobals, *control, button, childType, initial);
		SetupControl(control, native);
		return control;
	}
	virtual UIRadioButton* CreateRadioButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr, bool dummyInterimParent = false) override
	{
		UIRadioButton* control = new UIRadioButton;
		GtkWidget* button = gtk_radio_button_new(nullptr);
		GtkUIRadioButton* native = new GtkUIRadioButton(mGlobals, *control, button, childType, initial, dummyInterimParent);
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
		GtkUIBoxContainer* native = new GtkUIBoxContainer(mGlobals, *control);
		if (setup) native->ContainerApply(*control, *setup);
		SetupControl(control, native);
		return control;
	}
	virtual UIGridContainer* CreateGridContainer(const UIGridContainer::Setup* setup) override
	{
		UIGridContainer* control = new UIGridContainer;
		GtkUIGridContainer* native = new GtkUIGridContainer(mGlobals, *control);
		if (setup) native->ContainerApply(*control, *setup);
		SetupControl(control, native);
		return control;
	}
	virtual UIStackContainer* CreateStackContainer(const UIStackContainer::Setup* setup, bool snapTransition = false) override
	{
		UIStackContainer* control = new UIStackContainer;
		GtkUIStackContainer* native = new GtkUIStackContainer(mGlobals, *control, snapTransition);
		if (setup) native->ContainerApply(*control, *setup);
		SetupControl(control, native);
		return control;
	}
	virtual UIFrameContainer* CreateFrameContainer(const UIFrameContainer::Setup* setup) override
	{
		UIFrameContainer* control = new UIFrameContainer;
		GtkUIFrameContainer* native = new GtkUIFrameContainer(mGlobals, *control);
		if (setup) native->ContainerApply(*control, *setup);
		SetupControl(control, native);
		return control;
	}
	virtual UIScrollableContainer* CreateScrollableContainer(const UIScrollableContainer::Setup* setup) override
	{
		UIScrollableContainer* control = new UIScrollableContainer;
		GtkUIScrollableContainer* native = new GtkUIScrollableContainer(mGlobals, *control);
		if (setup) native->ContainerApply(*control, *setup);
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
	virtual UIWebView* CreateWebView() override
	{
	#ifdef USE_WEBKIT
		UIWebView* control = new UIWebView;
		GtkUIWebView* native = new GtkUIWebView(mGlobals, *control);
		SetupControl(control, native);
		return control;
	#else
		assertm(false, "CreateWebView() impl only exists with USE_WEBKIT");
		return nullptr;
	#endif
	}
	virtual UIProgressBar* CreateProgressBar(const char* pangoFontDescription) override
	{
		UIProgressBar* control = new UIProgressBar;
		GtkUIProgressBar* native = new GtkUIProgressBar(mGlobals, *control, pangoFontDescription);
		SetupControl(control, native);
		return control;
	}

	virtual UITreeView* CreateTreeView() override
	{
		UITreeView* control = new UITreeView;
		GtkUITreeView* native = new GtkUITreeView(mGlobals, *control);
		SetupControl(control, native);
		return control;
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
