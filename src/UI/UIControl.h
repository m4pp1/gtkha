#pragma once
#include "common.h"
#include "Property/PropertyData.h"

#define DECLARE_PROPERTY(ID) \
	static PropertyDef mDef##ID; \
	PropertyData m##ID { &mDef##ID };

#define DECLARE_PROPERTY_WITH_DEFAULT(ID, DEFAULT) \
	static PropertyDef mDef##ID; \
	PropertyData m##ID { &mDef##ID, DEFAULT };

#define DEFINE_PROPERTY(CLASS, ID, NAME, TYPE)	\
	PropertyDef CLASS::mDef##ID (NAME, TYPE);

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
	Separator,
};

enum EOrientation
{
	Horizontal,
	Vertical,
};

struct UIControl
{
	UIControl(EControlType type) : mType(type) {}
	virtual ~UIControl() {}
	
	EControlType mType;
    bool IsA(const EControlType type) const;

	bool mVisible = true;
	bool mEnabled = true; // interactive

	// painted myself into a corner here - there's no simple way of getting these to a constructor for derived types,
	// which is when setup is normally applied. so instead, we let the DeviceUI create the UIControl from the factory,
	// then set size parameters as before, and they are applied when we apply layout.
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

	UILabel() : UIControl(EControlType::Label) {}

	DECLARE_PROPERTY(Label);
};

struct UIButton : UIControl
{
	enum class EChildType
	{
		Text,
		Icon,
	};

	UIButton() : UIControl(EControlType::Button) 
	{
		mSizeX = 100; // fka ButtonWidth
		mSizeY = 80;  // fka ButtonHeight
	}

	DECLARE_PROPERTY(Label)                        // EChildType::Text
	DECLARE_PROPERTY_WITH_DEFAULT(LabelSuffix, "") // EChildType::Text
	DECLARE_PROPERTY(Icon)                         // EChildType::Icon
};

struct UIToggleButton : UIButton
{
	UIToggleButton()
		: UIButton()
	{
		mType = EControlType::ToggleButton;
	}

	DECLARE_PROPERTY_WITH_DEFAULT(Pressed, false);
};

struct UISlider : UIControl
{
	UISlider() : UIControl(EControlType::Slider)
	{
		mSizeX = 200; // fka SliderWidth
	}

	DECLARE_PROPERTY_WITH_DEFAULT(Value, 0.0f);

	// only valid for UI_GetState
	DECLARE_PROPERTY_WITH_DEFAULT(Min,  0.0f);
	DECLARE_PROPERTY_WITH_DEFAULT(Max,  1.0f);
	DECLARE_PROPERTY_WITH_DEFAULT(Step, 0.1f);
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

	struct Setup
	{
		~Setup()
		{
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
};

struct UIBoxContainer : UIContainer
{
	UIBoxContainer() : UIContainer(EControlType::BoxContainer) {}

	struct Setup : UIContainer::Setup
	{
		Setup(EOrientation orientation, int spacing = 0)
			: mOrientation(orientation)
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

		EOrientation mOrientation;
		int mSpacing;

		struct BoxPacking : public Packing
		{
			bool mExpand;
			bool mFill;
			int mPadding;
		};
	};
};

struct UISeparator : UIControl
{
	UISeparator() : UIControl(EControlType::Separator) {}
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
