#pragma once
#include "common.h"
#include "Property/Reflectable.h"

typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable

// Abstract UIControl state representations
// to be manipulated by Device methods
// then communicated to the platform layer control representations (eg. DeviceLayoutNode)

enum class EControlType
{
	Label,
	Button,
	ToggleButton,
	RadioButton,
	Slider,
	Listbox,
	Select,
	Image,
	BoxContainer,
	GridContainer,
	StackContainer,
	FrameContainer,
	ScrollableContainer,
	Separator,
	WebView,
	ProgressBar,
	TreeView,
};

enum EAlignment
{
	Left,
	Center,
	Right,
};
bool AlignmentFromString(const char* value, EAlignment& align); // initialize 'align' first

enum EOrientation
{
	Horizontal,
	Vertical,
};
bool OrientationFromString(const char* value, EOrientation& orient); // initialize 'orient' first

// doesn't require any interface, but does need to have a virtual destructor so we can delete it
class UIControlImpl
{
public:
	virtual ~UIControlImpl() {}
};

// - UIControl holds the various Properties for an individual control.
// - This state is propogated to its associated UIControlImpl class via UIState.
//   Can we use binding to achieve this too?
struct UIControl : Reflectable
{
	UIControl(EControlType type) : mType(type) {}
	virtual ~UIControl() { delete mImpl; }
	
	// #ControlType: possibly we can merge this with Reflectable interface?
	// - EControlType and 'FourCC GetType()' are kinda equivalent,
	//   it would be nice if we could lose one of these.
	// - We have a UIControl casting mechanism <at the bottom of this file>
	//   but no implicit relationship established between EControlType::X and UIX.
	//   They are held together with macro glue there
	// - The nice thing about IsA(), is it has the potential to handle hierachies,
	//   which GetType() cannot.
	//   Our IsA() is hardcoded at the bottom, but as it's only used in asserts
	//   that's possibly unnecessarily low-tech
	// - We managed to do some fancy templating with XPropertyData::Type,
	//   std::is_base_of<> in Reflectable::_Add(). Can we do anything there.
	//   I've also not touched traits.
	EControlType mType;
	bool IsA(const EControlType type) const;

	bool mVisible = true;
	BoolPropertyData mEnabled = BoolPropertyData(true); // strictly, this means 'interactive'
	std::string mDebugName;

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

	// our packer, eg. UILayoutNode::CreateControls(), can read this to allow individual controls to be set with 'fill' packing.
	// gtk's hexpand looked like it might be comparable, but doesn't give the same results.
	// #fill
	bool mParentFill = false;

	//virtual THash GetType() const override { return 'CBAS'; } << avoid creating to keep class abstract
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		_Add(data, "enabled", &mEnabled);
		_Add(data, "sizex",   &mSizeX);
		_Add(data, "sizey",   &mSizeY);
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
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
		_Add(data, "label", &mLabel);
	}

	FixedStringPropertyData mLabel;
};

static constexpr int ButtonWidth  = 140;
static constexpr int ButtonHeight = 70;
static constexpr int SliderWidth  = 160;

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
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
		_Add(data, "label",       &mLabel);
		_Add(data, "labelSuffix", &mLabelSuffix);
		_Add(data, "icon",        &mIcon);
		// only intended for UIToggleButton
		_Add(data, "pressed",     &mPressed);
	}

	FixedStringPropertyData mLabel;       // EChildType::Text
	FixedStringPropertyData mLabelSuffix; // EChildType::Text
	FixedStringPropertyData mIcon;        // EChildType::Icon
	BoolPropertyData mPressed = BoolPropertyData(false);
};

struct UIToggleButton : UIButton
{
	UIToggleButton()
		: UIButton()
	{
		mType = EControlType::ToggleButton;
	}

	virtual THash GetType() const override { return 'CTOG'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIButton::Reflect(data);
	}
};

struct UIRadioButton : UIToggleButton
{
	UIRadioButton()
		: UIToggleButton()
	{
		mType = EControlType::RadioButton;
	}

	virtual THash GetType() const override { return 'CRAD'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIToggleButton::Reflect(data);
	}
};

struct UISlider : UIControl
{
	UISlider() : UIControl(EControlType::Slider)
	{
		mSizeX.Set(SliderWidth);
	}

	virtual THash GetType() const override { return 'CSLI'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
		_Add(data, "value", &mValue);
		_Add(data, "min",   &mMin  );
		_Add(data, "max",   &mMax  );
		_Add(data, "step",  &mStep );
	}

	FloatPropertyData mValue = FloatPropertyData(0.0f);

	// only valid for UI_GetState
	FloatPropertyData mMin  = FloatPropertyData(0.0f);
	FloatPropertyData mMax  = FloatPropertyData(1.0f);
	FloatPropertyData mStep = FloatPropertyData(0.1f);
};

struct UIListbox : UIControl
{
	UIListbox()
		: UIControl(EControlType::Listbox)
	{
	}

	virtual THash GetType() const override { return 'CLST'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
	}

	struct Row
	{
		static constexpr int Flag_Large  = 0x0001;
		static constexpr int Flag_Italic = 0x0002;

		std::string mText;
		int mFlags = 0;
		int mID = -1;
	};
	int mSelected = -1;
	typedef std::vector<Row> TRowVector;
	TRowVector mRows;
	int mScrollIndex = -1;
	bool mAttemptPreserveScrollPositionOnDirty = false;
	mutable bool mDirty = false;
};

// there's definitely some scope for UISelect deriving UIListbox (if we split mOptions into mIDs[] and mLabels[])
struct UISelect : UIControl
{
	UISelect()
		: UIControl(EControlType::Select) 
	{
		mSizeX.Set(ButtonWidth);
		mSizeY.Set(ButtonHeight);
	}

	virtual THash GetType() const override { return 'CSEL'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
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
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
	}
};

struct UIContainer : UIControl
{
	UIContainer(EControlType type) : UIControl(type) {}

	virtual THash GetType() const override { return 'CCON'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
	}

	struct Setup
	{
		virtual ~Setup()
		{
			for(Child& child : mChildren)
				delete child.mPacking;
		}

		struct Packing
		{
			virtual ~Packing() = default;
		};

		struct Child
		{
			UIControl* mControl;
			Packing*   mPacking;
		};

		std::vector<Child> mChildren;
	};
};

struct UIBoxContainer : UIContainer
{
	UIBoxContainer(EOrientation orientation): UIContainer(EControlType::BoxContainer), mOrientation(orientation) {}

	virtual THash GetType() const override { return 'CBOX'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
	}

	struct Setup : UIContainer::Setup
	{
		Setup(int spacing = 0, bool homogeneous = false)
			: mSpacing(spacing)
			, mHomogeneous(homogeneous)
		{
		}

		void AddChild(UIControl* control, bool expand = false, bool fill = false, int padding = 0)
		{
			BoxPacking* packing = new BoxPacking;
			packing->mExpand = expand;
			packing->mFill = fill;
			packing->mPadding = padding;

			Child child;
			child.mControl = control;
			child.mPacking = packing;

			mChildren.push_back(child);
		}

		EOrientation mOrientation;
		int mSpacing;
		bool mHomogeneous;

		struct BoxPacking : public Packing
		{
			bool mExpand;
			bool mFill;
			int mPadding;
		};
	};

	const EOrientation mOrientation;
};

struct UIGridContainer : UIContainer
{
	UIGridContainer() : UIContainer(EControlType::GridContainer) {}
	
	virtual THash GetType() const override { return 'CGRI'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
	}

	struct Setup : UIContainer::Setup
	{
		Setup() {}

		void AddChild(UIControl* control, int column)
		{
			CellPacking* packing = new CellPacking;
			packing->mColumn = column;

			Child child;
			child.mControl = control;
			child.mPacking = packing;

			mChildren.push_back(child);
		}

		struct CellPacking : public Packing
		{
			int mColumn;
		};
	};
};

struct UIStackContainer : UIContainer
{
	UIStackContainer() : UIContainer(EControlType::StackContainer) {}

	virtual THash GetType() const override { return 'CSTA'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
		_Add(data, "selection", &mSelection);
	}

	IntPropertyData mSelection = IntPropertyData(-1);

	struct Setup : UIContainer::Setup
	{
		Setup() {}

		size_t AddPage(const std::string& pageName, const std::string& pageIcon)
		{
			Page page;
			page.mPageName = pageName;
			page.mPageIcon = pageIcon;
			mPages.push_back(page);
			return mPages.size() - 1;
		}

		void AddChild(UIControl* control, size_t page)
		{
			PagePacking* packing = new PagePacking;
			packing->mPageIndex = page;

			Child child;
			child.mControl = control;
			child.mPacking = packing;

			mChildren.push_back(child);
		}

		struct Page
		{
			std::string mPageName;
			std::string mPageIcon;
		};
		std::vector<Page> mPages;

		struct PagePacking : public Packing
		{
			size_t mPageIndex;
		};
	};
};

struct UIFrameContainer : UIContainer
{
	UIFrameContainer() : UIContainer(EControlType::FrameContainer) {}

	virtual THash GetType() const override { return 'CFRA'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
		_Add(data, "label", &mLabel);
	}

	struct Setup : UIContainer::Setup
	{
		Setup() {}

		void AddChild(UIControl* control)
		{
			Child child;
			child.mControl = control;
			child.mPacking = nullptr;

			assert(mChildren.size() == 0); // frame is only a container in gtk3, i can kinda see why
			mChildren.push_back(child);
		}
	};

	FixedStringPropertyData mLabel;
};

struct UIScrollableContainer : UIContainer
{
	UIScrollableContainer() : UIContainer(EControlType::ScrollableContainer) {}

	virtual THash GetType() const override { return 'CSCR'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
	}

	struct Setup : UIContainer::Setup
	{
		Setup(const bool hScroll, const bool vScroll)
			: mHScroll(hScroll)
			, mVScroll(vScroll)
		{
		}

		void AddChild(UIControl* control)
		{
			Child child;
			child.mControl = control;
			child.mPacking = nullptr;

			assert(mChildren.size() == 0); // per FrameContainer, we only accept a single child
			mChildren.push_back(child);
		}

		const bool mHScroll;
		const bool mVScroll;
	};
};

struct UISeparator : UIControl
{
	UISeparator() : UIControl(EControlType::Separator) {}

	virtual THash GetType() const override { return 'CSEP'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
	}
};

struct UIWebView : UIControl
{
	UIWebView() : UIControl(EControlType::WebView) {}

	static const char* TerminateURL;

	virtual THash GetType() const override { return 'CWEB'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
		_Add(data, "url", &mURL);
		_Add(data, "refresh", &mRefresh);
	}

	FixedStringPropertyData mURL;
	BoolPropertyData mRefresh = BoolPropertyData(false); // we can't identify URL being dirtied (only changed), so add a backup flag
};

struct UIProgressBar : UIControl
{
	UIProgressBar() : UIControl(EControlType::ProgressBar)
	{
		mSizeY.Set(ButtonHeight);
	}

	virtual THash GetType() const override { return 'CPRO'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		UIControl::Reflect(data);
		_Add(data, "value", &mValue);
		_Add(data, "label", &mLabel);
	}

	FloatPropertyData mValue = FloatPropertyData(0.0f);
	FixedStringPropertyData mLabel;
};

// for now this is just a shell and we'll manage it externally
struct UITreeView : UIControl
{
	UITreeView() : UIControl(EControlType::TreeView) {}

	virtual THash GetType() const override { return 'CTRE'; }
};

// clunky explicit polymorphism. note: IsA() is only called in asserts
inline bool UIControl::IsA(const EControlType testType) const
{
	// handle simple case first: direct match

	if (testType == mType)
		return true;

	// manually described inheritance we fudge because IsA() isn't a virtual function

	if (testType == EControlType::Button)
		return (mType == EControlType::ToggleButton) || (mType == EControlType::RadioButton);

	if (testType == EControlType::ToggleButton)
		return (mType == EControlType::RadioButton);

	return false;
}


struct UICast
{
	// See #ControlType
	// Macro shenanigans to maintain EControlType::X to class UIX relationship

	#define DEFINE_CONTROL_FIDDLY(CONTROL_CLASS, CONTROL_TYPE, METHOD_NAME) \
		/* eg. static const UIButton& ToButton(const UIControl& control) */ \
		static const CONTROL_CLASS& To##METHOD_NAME(const UIControl& control) \
		{ \
			assert(control.IsA(EControlType::CONTROL_TYPE)); \
			return (const CONTROL_CLASS&)control; \
		} \
		/* eg. static UIButton& ToButton(UIControl& control) */ \
		static CONTROL_CLASS& To##METHOD_NAME(UIControl& control) \
		{ \
			assert(control.IsA(EControlType::CONTROL_TYPE)); \
			return (CONTROL_CLASS&)control; \
		}

	#define DEFINE_CONTROL(X) DEFINE_CONTROL_FIDDLY(UI##X, X, X)

		DEFINE_CONTROL(Button)
		DEFINE_CONTROL(ToggleButton)
		DEFINE_CONTROL(RadioButton)
		DEFINE_CONTROL(Slider)
		DEFINE_CONTROL(Label)
		DEFINE_CONTROL(Listbox)
		DEFINE_CONTROL(Select)
		DEFINE_CONTROL(Image)
		DEFINE_CONTROL(BoxContainer)
		DEFINE_CONTROL(GridContainer)
		DEFINE_CONTROL(StackContainer)
		DEFINE_CONTROL(FrameContainer)
		DEFINE_CONTROL(ScrollableContainer)
		DEFINE_CONTROL(WebView)
		DEFINE_CONTROL(ProgressBar)
		DEFINE_CONTROL(TreeView)

	#undef DEFINE_CONTROL
	#undef DEFINE_CONTROL_FIDDLY
};
