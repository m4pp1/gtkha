#pragma once
#include "common.h"

typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable

// Abstract UIControl state representations
// to be manipulated by Device methods
// then communicated to the platform layer control representations (LiveDevices)

enum class EControlType
{
	Label,
	Button,
	ToggleButton,
	Slider,
	Select,
	Image,
	BoxContainer,
};

struct UIControl
{
	UIControl(EControlType type) : mType(type) {}
	virtual ~UIControl() {}
	
	EControlType mType;
    bool IsA(const EControlType type) const;

	bool mVisible = true;
	bool mEnabled = true; // interactive

	// only used during setup, no dynamic functionality (TODO: mSetup_ ?)
	static constexpr int Auto = -1;
	int mSizeX = Auto;
	int mSizeY = Auto;

	// it's simpler if a UIState can just hold UIControl* pointers, though the implementation may not derive these structs
	// store something platform specific here for the factory and internals to manage
	void* mImpl = nullptr;
};

struct UILabel : UIControl
{
	enum class EEllipsize { Start, End, None };

	UILabel(EEllipsize ellipsize = EEllipsize::None) : UIControl(EControlType::Label), mEllipsize(ellipsize) {}

	std::string mLabel;

	// only used during setup, no dynamic functionality
	EEllipsize mEllipsize;
};

struct UIButton : UIControl
{
	enum class EChildType
	{
		Text,
		Icon,
	};

	UIButton(EChildType childType = EChildType::Text, const char* initial = nullptr)
		: UIControl(EControlType::Button)
		, mChildType(childType) 
	{
		if (initial)
		{
			switch(childType)
			{
			case EChildType::Text: mLabel = initial; break;
			case EChildType::Icon: mIcon = initial; break;
			}
		}
	}

	EChildType mChildType;
	std::string mLabel; // EChildType::Text
	std::string mIcon;  // EChildType::Icon
};

struct UIToggleButton : UIButton
{
	UIToggleButton(EChildType childType = EChildType::Text, const char* initial = nullptr) 
		: UIButton(childType, initial)
	{
		mType = EControlType::ToggleButton;
	}

	bool mPressed = false;
};

struct UISlider : UIControl
{
	UISlider(const bool drawValue = true) : UIControl(EControlType::Slider), mDrawValue(drawValue) {}

	float mValue = 0;

	// only valid for UI_GetState
	float mMin = 0;
	float mMax = 1;
	float mStep = 0.1f; 

	// only used during setup, no dynamic functionality
	bool mDrawValue;
};

struct UISelect : UIControl
{
	UISelect() : UIControl(EControlType::Select) {}

	int mSelected = -1;
	struct Pair
	{
		std::string mID;
		std::string mText;
	};
	std::vector<Pair> mOptions;
};

struct UIImage : UIControl
{
	UIImage() : UIControl(EControlType::Image) {}

	GdkPixbuf* mPixBuf = nullptr; // TODO: #pixbuf obviously not very portable
};

struct UIContainer : UIControl
{
	UIContainer(EControlType type) : UIControl(type) {}
	virtual ~UIContainer() override
	{
		// delete the children's data here, rather than in the Child struct, to avoid double-free issues with temporaries/resize
		for(Child& child : mChildren)
			delete child.mPacking;
	}

	struct Packing {};

	struct Child
	{
		int        mControlIndex;
		Packing*   mPacking;
	};

	std::vector<Child> mChildren;
};

struct UIBoxContainer : UIContainer
{
	enum EOrientation
	{
		Horizontal,
		Vertical
	};

	UIBoxContainer(EOrientation orientation, int spacing = 0)
		: UIContainer(EControlType::BoxContainer)
		, mOrientation(orientation)
		, mSpacing(spacing)
	{
	}

	void AddChild(int controlIndex, bool expand = false, bool fill = false, int padding = 0)
	{
		BoxPacking* packing = new BoxPacking;
		packing->mExpand = expand;
		packing->mFill = fill;
		packing->mPadding = padding;

		Child child;
		child.mControlIndex = controlIndex;
		child.mPacking = packing;

		mChildren.push_back(child);
	}

	struct BoxPacking : public Packing
	{
		bool mExpand;
		bool mFill;
		int mPadding;
	};

	EOrientation mOrientation;
	int mSpacing;
};

// clunky explicit polymorphism. note: IsA() is only called in asserts
inline bool UIControl::IsA(const EControlType type) const
{
    if (type == mType)
        return true;

    if (mType == EControlType::ToggleButton && type == EControlType::Button)
        return true;

    return false;
}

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
