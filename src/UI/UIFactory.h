#pragma once
#include "common.h"
#include "UI/UIControl.h"

class ControlCreatedHandler
{
public:
	virtual void ControlCreated(UIControl* control) = 0;
};

class UIFactory
{
public:
	UIFactory() {}
	virtual ~UIFactory() {}

	// state which persists accross several Create* calls()
	struct State
	{
	};
	virtual void SetState(const State& state) = 0;
	struct CallbackData
	{
		void (*mCallbackFunction)(void* param, UIControl* control) = nullptr;
		void* mCallbackParam = nullptr;
	};
	void PushCallbackData(const CallbackData& callback) { mCallbackDatas.push_back(callback); }
	void PopCallbackData() { mCallbackDatas.pop_back(); }
	void SetControlCreatedHandler(ControlCreatedHandler* handler) { mControlCreatedHandler = handler; }

	// possibly we rework parameters into a hierarchy of setup structs to avoid duplication of them in implementations
	virtual UILabel* CreateLabel(UILabel::EEllipsize ellipsize = UILabel::EEllipsize::None, EAlignment justify = EAlignment::Left, const char* pangoFontDescription = nullptr) = 0;
	virtual UIButton* CreateButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) = 0;
	virtual UIToggleButton* CreateToggleButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) = 0;
	virtual UIRadioButton* CreateRadioButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr, bool dummyInterimParent = false) = 0;
	virtual UISlider* CreateSlider(const bool drawValue = true) = 0;
	virtual UIListbox* CreateListbox() = 0;
	virtual UISelect* CreateSelect() = 0;
	virtual UIImage* CreateImage() = 0;
	virtual UIBoxContainer* CreateBoxContainer(EOrientation orientation, const UIBoxContainer::Setup* setup = nullptr) = 0; // note: setup will be deleted once layout is complete
	virtual UIGridContainer* CreateGridContainer(const UIGridContainer::Setup* setup = nullptr) = 0;
	virtual UIStackContainer* CreateStackContainer(const UIStackContainer::Setup* setup = nullptr, bool snapTransition = false) = 0;
	virtual UIFrameContainer* CreateFrameContainer(const UIFrameContainer::Setup* setup = nullptr) = 0;
	virtual UIScrollableContainer* CreateScrollableContainer(const UIScrollableContainer::Setup* setup = nullptr) = 0;
	virtual UISeparator* CreateSeparator(EOrientation orientation) = 0;
	virtual UIWebView* CreateWebView() = 0;
	virtual UIProgressBar* CreateProgressBar(const char* pangoFontDescription = nullptr) = 0; // pango isn't really portable
	virtual UITreeView* CreateTreeView() = 0;

protected:
	// derived implementation are responsible for calling this after each control is created
	ControlCreatedHandler* mControlCreatedHandler = nullptr;

	const CallbackData* GetCallbackData() const
	{
		if (mCallbackDatas.size())
			return &mCallbackDatas.back();

		return nullptr;
	}

private:
	std::vector<CallbackData> mCallbackDatas;
};
