#pragma once
#include "common.h"
#include "Property/PropertyDef.h"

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

struct UIControl : Reflectable
{
	UIControl(EControlType type) : mType(type) {}
	virtual ~UIControl() { delete mImpl; }
	
	// possibly we can merge this with Reflectable interface?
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
	IntPropertyData mSizeX = IntPropertyData(Auto);
	IntPropertyData mSizeY = IntPropertyData(Auto);

    //virtual THash GetType() const override { return 'CBAS'; } << avoid creating to keep class abstract
    virtual void Reflect(PropReflectData& data) const override
    {
        // we could use macros here, but i'm a bit macro'd out after the last implementation
        data.Add(PropertyDef("sizex", PropertyType::Int, offsetof(UIControl, mSizeX), sizeof(mSizeX)));
        data.Add(PropertyDef("sizey", PropertyType::Int, offsetof(UIControl, mSizeY), sizeof(mSizeY)));
    }

	// it's simpler if a UIState can just hold UIControl* pointers, though the implementation may not derive these structs
	// store something platform specific here for the factory and internals to manage
	UIControlImpl* mImpl = nullptr;
};

struct UILabel : UIControl
{
	enum class EEllipsize { Start, End, None };

	UILabel() : UIControl(EControlType::Label) {}

    virtual THash GetType() const override { return 'CLAB'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
        data.Add(PropertyDef("label", PropertyType::FixedString, offsetof(UILabel, mLabel), sizeof(mLabel)));
    }

    FixedStringPropertyData mLabel;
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
		mSizeX.Set(ButtonWidth);
		mSizeY.Set(ButtonHeight);
	}

    virtual THash GetType() const override { return 'CBUT'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
        data.Add(PropertyDef("label",       PropertyType::FixedString, offsetof(UIButton, mLabel),       sizeof(mLabel      )));
        data.Add(PropertyDef("labelSuffix", PropertyType::FixedString, offsetof(UIButton, mLabelSuffix), sizeof(mLabelSuffix)));
        data.Add(PropertyDef("icon",        PropertyType::FixedString, offsetof(UIButton, mIcon),        sizeof(mIcon       )));
    }

    FixedStringPropertyData mLabel;       // EChildType::Text
    FixedStringPropertyData mLabelSuffix; // EChildType::Text
	FixedStringPropertyData mIcon;        // EChildType::Icon
};

struct UIToggleButton : UIButton
{
	UIToggleButton()
		: UIButton()
	{
		mType = EControlType::ToggleButton;
	}

    virtual THash GetType() const override { return 'CTOG'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIButton::Reflect(data);
        data.Add(PropertyDef("pressed", PropertyType::Bool, offsetof(UIToggleButton, mPressed), sizeof(mPressed)));
    }

    BoolPropertyData mPressed = BoolPropertyData(false);
};

struct UISlider : UIControl
{
	UISlider() : UIControl(EControlType::Slider)
	{
		mSizeX.Set(SliderWidth);
	}

    virtual THash GetType() const override { return 'CSLI'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
        data.Add(PropertyDef("value", PropertyType::Float, offsetof(UISlider, mValue), sizeof(mValue)));
        data.Add(PropertyDef("min",   PropertyType::Float, offsetof(UISlider, mMin  ), sizeof(mMin  )));
        data.Add(PropertyDef("max",   PropertyType::Float, offsetof(UISlider, mMax  ), sizeof(mMax  )));
        data.Add(PropertyDef("step",  PropertyType::Float, offsetof(UISlider, mStep ), sizeof(mStep )));
    }

    FloatPropertyData mValue = FloatPropertyData(0.0f);

	// only valid for UI_GetState
    FloatPropertyData mMin  = FloatPropertyData(0.0f);
    FloatPropertyData mMax  = FloatPropertyData(1.0f);
    FloatPropertyData mStep = FloatPropertyData(0.1f);
};

struct UISelect : UIControl
{
	UISelect()
		: UIControl(EControlType::Select) 
	{
		mSizeX.Set(ButtonWidth);
	}

    virtual THash GetType() const override { return 'CSEL'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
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

    virtual THash GetType() const override { return 'CIMG'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
	}

	GdkPixbuf* mPixBuf = nullptr; // TODO: #pixbuf obviously not very portable
};

struct UIContainer : UIControl
{
	UIContainer(EControlType type) : UIControl(type) {}

    virtual THash GetType() const override { return 'CCON'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
	}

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

    virtual THash GetType() const override { return 'CBOX'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
	}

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

    virtual THash GetType() const override { return 'CSEP'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
	}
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
