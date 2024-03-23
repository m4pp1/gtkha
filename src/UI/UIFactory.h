#pragma once
#include "common.h"
#include "UI/UIState.h"

// Use UIFactory from your DeviceUI::CreateUIControls() to create them,
// then manipulate their data from within other DeviceUI methods
typedef void (*TUICallback)(void* param, UIControl* control);
struct UIFactoryState
{
	TUICallback mCallbackFunction;
	void* mCallbackParam;
};

class UIFactory
{
public:
	UIFactory() {}
	virtual ~UIFactory() {}

	// state which persists accross several Create* calls()
	virtual void SetState(const UIFactoryState* FactoryState) = 0;

	// possibly we rework parameters into a hierarchy of setup structs to avoid duplication of them in implementations
	virtual UILabel* CreateLabel(UILabel::EEllipsize ellipsize = UILabel::EEllipsize::None) = 0;
	virtual UIButton* CreateButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) = 0;
	virtual UIToggleButton* CreateToggleButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) = 0;
	virtual UISlider* CreateSlider(const bool drawValue = true) = 0;
	virtual UISelect* CreateSelect() = 0;
	virtual UIImage* CreateImage() = 0;
	virtual UIBoxContainer* CreateBoxContainer(UIBoxContainer::EOrientation orientation, int spacing = 0) = 0; // probably packing goes here
};
