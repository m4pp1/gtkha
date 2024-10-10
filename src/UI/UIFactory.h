#pragma once
#include "common.h"
#include "UI/UIControl.h"

class UIFactory
{
public:
	UIFactory() {}
	virtual ~UIFactory() {}

	// state which persists accross several Create* calls()
	struct State
	{
		void (*mCallbackFunction)(void* param, UIControl* control);
		void* mCallbackParam;
	};
	virtual void SetState(const State* state) = 0;

	// possibly we rework parameters into a hierarchy of setup structs to avoid duplication of them in implementations
	virtual UILabel* CreateLabel(UILabel::EEllipsize ellipsize = UILabel::EEllipsize::None) = 0;
	virtual UIButton* CreateButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) = 0;
	virtual UIToggleButton* CreateToggleButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) = 0;
	virtual UISlider* CreateSlider(const bool drawValue = true) = 0;
	virtual UIListbox* CreateListbox() = 0;
	virtual UISelect* CreateSelect() = 0;
	virtual UIImage* CreateImage() = 0;
	virtual UIBoxContainer* CreateBoxContainer(const UIBoxContainer::Setup* setup) = 0; // note: setup will be deleted once layout is complete
	virtual UISeparator* CreateSeparator(EOrientation orientation) = 0;
};
