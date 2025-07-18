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
	virtual UILabel* CreateLabel(UILabel::EEllipsize ellipsize = UILabel::EEllipsize::None, bool justifyCentre = false) = 0;
	virtual UIButton* CreateButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) = 0;
	virtual UIToggleButton* CreateToggleButton(UIButton::EChildType childType = UIButton::EChildType::Text, const char* initial = nullptr) = 0;
	virtual UISlider* CreateSlider(const bool drawValue = true) = 0;
	virtual UIListbox* CreateListbox() = 0;
	virtual UISelect* CreateSelect() = 0;
	virtual UIImage* CreateImage() = 0;
	virtual UIBoxContainer* CreateBoxContainer(EOrientation orientation, const UIBoxContainer::Setup* setup = nullptr) = 0; // note: setup will be deleted once layout is complete
	virtual UIGridContainer* CreateGridContainer(const UIGridContainer::Setup* setup = nullptr) = 0;
	virtual UIStackContainer* CreateStackContainer(const UIStackContainer::Setup* setup = nullptr) = 0;
	virtual UIFrame* CreateFrame(const UIFrame::Setup* setup) = 0;
	virtual UISeparator* CreateSeparator(EOrientation orientation) = 0;
	#ifdef USE_WEBKIT
	virtual UIWebView* CreateWebView() = 0;
	#endif

	virtual void ContainerApply(UIBoxContainer& container, const UIBoxContainer::Setup& setup) = 0;
	virtual void ContainerApply(UIGridContainer& container, const UIGridContainer::Setup& setup) = 0;
	virtual void ContainerApply(UIStackContainer& container, const UIStackContainer::Setup& setup) = 0;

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
