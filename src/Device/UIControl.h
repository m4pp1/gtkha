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

	bool mVisible = true;
	bool mEnabled = true; // interactive

	// only used during setup, no dynamic functionality (TODO: mSetup_ ?)
	static constexpr int Auto = -1;
	int mSizeX = Auto;
	int mSizeY = Auto;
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

// declare these helpers afterwards to reduce duplicated code in GtkUIControl derived clases
// note they aren't members, which avoids some of the const shenanigans
inline UILabel& ToLabel(const UIControl& control)
{
	assert(control.mType == EControlType::Label);
	return (UILabel&)control;
}

inline UIButton& ToButton(const UIControl& control)
{
	assert(control.mType == EControlType::Button || control.mType == EControlType::ToggleButton);
	return (UIButton&)control;
}

inline UIToggleButton& ToToggleButton(const UIControl& control)
{
	assert(control.mType == EControlType::ToggleButton);
	return (UIToggleButton&)control;
}

inline UISlider& ToSlider(const UIControl& control)
{
	assert(control.mType == EControlType::Slider);
	return (UISlider&)control;
}

inline UISelect& ToSelect(const UIControl& control)
{
	assert(control.mType == EControlType::Select);
	return (UISelect&)control;
}

inline UIImage& ToImage(const UIControl& control)
{
	assert(control.mType == EControlType::Image);
	return (UIImage&)control;
}

inline UIBoxContainer& ToBoxContainer(const UIControl& control)
{
	assert(control.mType == EControlType::BoxContainer);
	return (UIBoxContainer&)control;
}
