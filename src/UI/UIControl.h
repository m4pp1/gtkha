#pragma once
#include "common.h"
#include "Property/PropertyData.h"

#define DECLARE_PROPERTY(ID) \
	static PropertyDef mDef##ID; \
	PropertyData m##ID { &mDef##ID };

#define DEFINE_PROPERTY(CLASS, ID, NAME, DEFAULT) \
	PropertyDef CLASS::mDef##ID (NAME, DEFAULT);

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

// doesn't require any interface, but does need to have a virtual destructor so we can delete it
class UIControlImpl
{
public:
	virtual ~UIControlImpl() {}
};

struct UIControl
{
	UIControl(EControlType type) : mType(type) {}
	virtual ~UIControl() { delete mImpl; }
	
	EControlType mType;
    bool IsA(const EControlType type) const;

	bool mVisible = true;
	bool mEnabled = true; // interactive

	// original comment:
	// painted myself into a corner here - there's no simple way of getting these to a constructor for derived types,
	// which is when setup is normally applied. so instead, we let the DeviceUI create the UIControl from the factory,
	// then set size parameters as before, and they are applied when we apply layout.
	// addendum: 
	// - take care when copying from a Property as you may stomp derived UIControls values, favour CopyAssignedProperty to bind.
	//   i toyed with moving the default into the BasicDeviceFactory property, but this makes it more complicated to override all 'button's
	// - tbh binding is redundant as (at time of writing) these are only used during control creation
	static constexpr int Auto = -1;
	DECLARE_PROPERTY(SizeX) // int mSizeX = Auto;
	DECLARE_PROPERTY(SizeY) // int mSizeY = Auto;

	// it's simpler if a UIState can just hold UIControl* pointers, though the implementation may not derive these structs
	// store something platform specific here for the factory and internals to manage
	UIControlImpl* mImpl = nullptr;
};

struct UILabel : UIControl
{
	enum class EEllipsize { Start, End, None };

	UILabel() : UIControl(EControlType::Label) {}

	DECLARE_PROPERTY(Label);
};

static constexpr int ButtonWidth  = 100;
static constexpr int ButtonHeight = 80;
static constexpr int SliderWidth  = 200;

struct UIButton : UIControl
{
	enum class EChildType
	{
		Text,
		Icon,
	};

	UIButton() : UIControl(EControlType::Button) 
	{
		mSizeX.SetInt(ButtonWidth);
		mSizeY.SetInt(ButtonHeight);
	}

	DECLARE_PROPERTY(Label)       // EChildType::Text
	DECLARE_PROPERTY(LabelSuffix) // EChildType::Text
	DECLARE_PROPERTY(Icon)        // EChildType::Icon
};

struct UIToggleButton : UIButton
{
	UIToggleButton()
		: UIButton()
	{
		mType = EControlType::ToggleButton;
	}

	DECLARE_PROPERTY(Pressed);
};

struct UISlider : UIControl
{
	UISlider() : UIControl(EControlType::Slider)
	{
		mSizeX.SetInt(SliderWidth);
	}

	DECLARE_PROPERTY(Value);

	// only valid for UI_GetState
	DECLARE_PROPERTY(Min);
	DECLARE_PROPERTY(Max);
	DECLARE_PROPERTY(Step);
};

struct UISelect : UIControl
{
	UISelect()
		: UIControl(EControlType::Select) 
	{
		mSizeX.SetInt(ButtonWidth);
	}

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
