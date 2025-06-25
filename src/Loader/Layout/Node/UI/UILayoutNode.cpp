#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "Device/Refresh.h" // not ideal
#include "Device/BaseClasses/DeviceFactory.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"
#include "Message/MessageHandler.h"
#include "Message/MessageWorker.h"
#include "Loader/Main.h" // weird cycle?
#include "Util/ParseText.h"
#include "Util/Exec.h"
#include <unistd.h>

// TODO: move me, just required for ImageUILayoutNode
#include "Util/MJPEG.h"
#include <gdk-pixbuf/gdk-pixbuf.h> // TODO: #pixbuf obviously not very portable

//
//
//

static UIMain* gUIMain;
static bool gInCallback; // equivalent of same flag in LiveDevice to prevent reentrancy when we update ui

//
// TODO: move all these functions after the derived class implementations or move those implementations out
//

void UILayoutNode::Static_SetUIMain(UIMain* uiMain)
{
	gUIMain = uiMain;
}

// from Device* Reader::CreateDeviceFromHNode(const HNode& deviceNode)
bool UILayoutNode::Load(const HNode* hNode, const InitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	mUpdateFrequency = RefreshHandler::DefaultUpdateFrequency;
	if (const char* value = hNode->GetValue("frequency"))
		mUpdateFrequency = atof(value);

	bool error = false;
	const char* label = nullptr;
	const Reflectable::Data& reflectionData = GetReflectionData(); // cache this? [per Device::RefreshFrom()]
	for(const PropertyDef& def : reflectionData.mDefs)
	{
		const char* defName = def.mName;
		const int flags = def.mFlags;
		
		if (flags & PropertyDef::Flag_ConfigIgnore)
			;
		else if (const char* text = hNode->GetValue(defName))
		{
			switch(def.mType)
			{
			case PropertyType::Bool:
				if (BoolPropertyData* typedData = GetPropDataFor<BoolPropertyData>(def))
					typedData->Set(!strcmp(text,"true") || atoi(text)==1);
				break;
			case PropertyType::Int:
				if (IntPropertyData* typedData = GetPropDataFor<IntPropertyData>(def))
					typedData->Set(atoi(text));
				break;
			case PropertyType::Float:
				if (FloatPropertyData* typedData = GetPropDataFor<FloatPropertyData>(def))
					typedData->Set(atof(text));
				break;
			case PropertyType::FixedString:
				if (FixedStringPropertyData* typedData = GetPropDataFor<FixedStringPropertyData>(def))
				{
					label = text;
					if (flags & PropertyDef::Flag_ConfigParseText)
						typedData->Set(ParseText(text));
					else
						typedData->Set(text);
				}
				break;
			default:
				printf("unhandled type: %d\n", (int)def.mType); // eg. definitely don't know how to parse enums
				break;
			}
		}
		else if (flags & PropertyDef::Flag_ConfigMandatory)
		{
			printf("%s: missing param from section=%s (label=%s)\n", defName, hNode->GetID(), label); // TODO: config file name
			error = true;
		}
	}
	assert(!error);
	return (error == false);
}

void UILayoutNode::RegisterForRefresh(RefreshHandler& refresh)
{
	if (mIsDynamic)
		refresh.AddUINode(this, mUpdateFrequency);

	mWorker = refresh.GetWorker(mUpdateFrequency);
}

void UILayoutNode::PostAttach()
{
	gUIMain->PostAttach(mControls);
}

void UILayoutNode::Static_PostRefresh(UILayoutNode* uiNode)
{
	uiNode->CopyPropertiesToUIControls();

	// CopyUIControlToNative() calls CopyUIControlToNative(), which definitely needs guarding.
	// i've chosen to guard the whole update, which is possibly excessive - callers could do this themselves
	std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);
	uiNode->CopyUIControlToNative();
}

void UILayoutNode::CopyUIControlToNative()
{
	gInCallback = true;
	gUIMain->CopyUIControlToNative(mControls);
	gInCallback = false;
}

UILayoutNode::~UILayoutNode()
{
	if (mIsDynamic)
		RefreshHandler::Static_RemoveUINode(this);
}

//
//
//

class LabelUILayoutNode : public UILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "uilabel"; }

	// Reflectable
	virtual THash GetType() const override { return 'LLAB'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "text",   &mText,   PropertyDef::Flag_ConfigParseText);
		_Add(data, "getCmd", &mGetCmd, 0); // Labels used PropertyDef::Flag_ConfigMandatory, seems unncecessary
		_Add(data, "width",  &mWidth,  0);
	}

	// UILayoutNode
	bool Load(const HNode* hNode, const InitData& init)
	{
		if (!UILayoutNode::Load(hNode, init))
			return false;

		if (strlen(mGetCmd.Get()))
			mIsDynamic = true;

		return true;
	}

	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		mLabel = uiFactory->CreateLabel();
		mLabel->mSizeX.Set(mWidth.Get());

		#ifdef USE_BINDING
		PropertyBinding::Bind(
			this,   &mText, 
			mLabel, &mLabel->mLabel, 
			USE_BINDING_BIDIRECTIONAL);
		#endif		
	}

	virtual void Worker_Refresh() override
	{
		if (const char* cmd = mGetCmd.Get(); strlen(cmd))
		{
			Exec::TStringArray lines;
			int ret = Exec::Run(cmd, false, &lines);
			if (ret == 0)
				if (lines.size())
					mText.Set(ParseText(lines[0]).c_str());
		}
	}

	#ifdef USE_BINDING
	#else
	virtual void CopyPropertiesToUIControls() override
	{
		mLabel->mLabel.Set(mText.Get());

		UINode::CopyPropertiesToUIControls();
	}
	#endif

	// properties
	FixedStringPropertyData mText;
	FixedStringPropertyData mGetCmd;
	IntPropertyData         mWidth  = IntPropertyData(UIControl::Auto);

	// controls
	UILabel* mLabel;
};

//
//
//

class BaseButtonUILayoutNode : public UILayoutNode
{
public:
	// Reflectable
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "label", &mText,  PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		_Add(data, "sizex", &mSizeX);
		_Add(data, "sizey", &mSizeY);
	}

	// UINode
	BaseButtonUILayoutNode()
		: UILayoutNode()
	{
	}

	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override
	{
		printf("BaseButtonUILayoutNode::UIEvent\n");
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		printf("BaseButtonUILayoutNode::Worker_Message\n");
	}

	#ifdef USE_BINDING
	#else
	virtual void CopyPropertiesToUIControls() override
	{
		mButton->mLabel.Set(mText.Get());

		UINode::CopyPropertiesToUIControls();
	}
	#endif

	void ResizeButton()
	{
		// TODO: #copyassigned used to handle this, the quirk is we need to know where to copy it
		if (mSizeX.Get() != UIControl::Auto) mButton->mSizeX = mSizeX.Get();
		if (mSizeY.Get() != UIControl::Auto) mButton->mSizeY = mSizeY.Get();
	}

	// properties
	FixedStringPropertyData mText;
	IntPropertyData         mSizeX = IntPropertyData(-1); // previously declared in (base) Device, but only used by Button/Toggle
	IntPropertyData         mSizeY = IntPropertyData(-1); // so just move them here to avoid clutter. can move later if required.

	// controls
	UIButton* mButton;
};

//
//
//

class ButtonUILayoutNode : public BaseButtonUILayoutNode
{
public:
	static constexpr bool ButtonsNoisy = false;

	// static
	static const char* Static_GetNodeName() { return "uibutton"; }

	// Reflectable
	virtual THash GetType() const override { return 'LBUT'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BaseButtonUILayoutNode::Reflect(data);

		_Add(data, "clickCmd",    &mClickCmd,    PropertyDef::Flag_ConfigMandatory);
	}

	// UINode
	ButtonUILayoutNode()
		: BaseButtonUILayoutNode()
	{
	}

	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		mButton = uiFactory->CreateButton();
		ResizeButton();

		#ifdef USE_BINDING
		PropertyBinding::Bind(this, &mText, mButton, &mButton->mLabel, false);
		#endif
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		const char* cmd = mClickCmd.Get();
	
		int ret = Exec::Run(cmd, !ButtonsNoisy);
	
		if (ButtonsNoisy)
			printf("Buttons: click: %s returned %d\n", cmd, ret);
	}	

	// properties
	FixedStringPropertyData mClickCmd;
};

//
//
//

class ToggleButtonUILayoutNode : public BaseButtonUILayoutNode
{
public:
	const bool TogglesNoisy = false;

	// static
	static const char* Static_GetNodeName() { return "uitoggle"; }

	// Reflectable
	virtual THash GetType() const override { return 'LTOG'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BaseButtonUILayoutNode::Reflect(data);

		_Add(data, "enabled",    &mEnabled,    PropertyDef::Flag_ConfigIgnore);
		_Add(data, "checkCmd",   &mCheckCmd,   PropertyDef::Flag_ConfigMandatory);
		_Add(data, "enableCmd",  &mEnableCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "disableCmd", &mDisableCmd, PropertyDef::Flag_ConfigMandatory);
	}

	// UILLayoutNode
	ToggleButtonUILayoutNode()
		: BaseButtonUILayoutNode()
	{
		// our caller checks mIsDynamic, so we need to set it here (or ctor)
		mIsDynamic = true;
	}

	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		mButton = uiFactory->CreateToggleButton();
		ResizeButton();

		#ifdef USE_BINDING
		PropertyBinding::Bind(this, &mText,    mButton, &mButton->mLabel,   false);
		PropertyBinding::Bind(this, &mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
		#endif
	}

	// implementation note:
	// - Toggles used the original class design, where Refresh created a clone of the class,
	//   ran refresh on it on the worker thread, then did a copy back on the main thread.
	// - In an attempt to reduce copying, UINode runs the worker update on the live data.
	//   However, this means state is updated immediately and also risks threading issues.
	// - We workaround the threading issues with mDataMutex, but the UIControl state
	//   will still be updated immediately due to the binding.
	//   Note that the UIControl state won't be copied back to gtk until the 
	//   refresh completes on the main thread though
	// - I toyed with the idea of 'lazy bindings', which are similar to bindings,
	//   but copied at a later date (eg. end of refresh). I don't think that helps us here,
	//   though maybe it's more useful when we can read from Sources
	virtual void Worker_Refresh() override
	{
		std::string cmd = mCheckCmd.Get();
	
		int ret = Exec::Run(cmd.c_str(), !TogglesNoisy);
		// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
		// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
		bool enabled = (ret == 0);
	
		if (TogglesNoisy)
			printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

		// note: USE_BINDING will propogate (Toggles just set the flag, but it was running from a clone)
		// but only update the UIControl data, no gtk logic will run
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);
			//sleep(4); // enable and breakpoint lock in Static_Control_Callback, confirms other thread will wait
			mEnabled.Set(enabled);
		}
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		bool pressed;
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);
			pressed = mEnabled.Get();
		}

		const char* cmd = pressed ? mEnableCmd.Get() : mDisableCmd.Get();
	
		int ret = Exec::Run(cmd, !TogglesNoisy);
	
		if (TogglesNoisy)
			printf("Toggles: click: %s returned %d\n", cmd, ret);
	
		// note: we'll leave the button state in the 'new' state and assume it worked
		// rather than Refresh()ing now
	}

	// properties
	BoolPropertyData        mEnabled = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mEnableCmd;
	FixedStringPropertyData mDisableCmd;
};

//
//
//

class SliderUILayoutNode : public UILayoutNode
{
public:
	const bool SlidersNoisy = false;

	// static
	static const char* Static_GetNodeName() { return "uislider"; }

	// Reflectable
	virtual THash GetType() const override { return 'LSLI'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "label",   &mText,   PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		_Add(data, "value",   &mValue,  PropertyDef::Flag_ConfigIgnore   );
		_Add(data, "getCmd",  &mGetCmd, PropertyDef::Flag_ConfigMandatory);
		_Add(data, "setCmd",  &mSetCmd, PropertyDef::Flag_ConfigMandatory);
	}

	// UILLayoutNode
	SliderUILayoutNode()
		: UILayoutNode()
	{
		// our caller checks mIsDynamic, so we need to set it here (or ctor)
		mIsDynamic = true;
	}

	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		mLabel  = uiFactory->CreateLabel();
		mSlider = uiFactory->CreateSlider();

		#ifdef USE_BINDING
		PropertyBinding::Bind(this, &mText,  mLabel,  &mLabel->mLabel,  false);
		PropertyBinding::Bind(this, &mValue, mSlider, &mSlider->mValue, USE_BINDING_BIDIRECTIONAL);
		#endif
	}

	virtual void Worker_Refresh() override
	{
		const char* cmd = mGetCmd.Get();
		Exec::TStringArray results;
		int errorlevel = Exec::Run(cmd, false, &results);
		if (errorlevel == 0)
		{
			for(const std::string& stlLine : results)
			{
				const char* line = stlLine.c_str();

				float value = 0;
				if (sscanf(line, "%f", &value) == 1)
				{
					if (SlidersNoisy)
						printf("Sliders: refresh: %s returned %.02f\n", cmd, value);

					std::lock_guard<std::recursive_mutex> lock(mDataMutex);
					mValue.Set(value);
				}

				return;
			}
		}
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		float value;
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);
			value = mValue.Get();
		}

		char cmd[512];
		sprintf(cmd, "%s %.02f", mSetCmd.Get(), value);

		int ret = Exec::Run(cmd, !SlidersNoisy, nullptr);

		if (SlidersNoisy)
			printf("Sliders: click: %s returned %d\n", cmd, ret);
	}

	// properties
	FixedStringPropertyData mText;
	FloatPropertyData       mValue = FloatPropertyData(0.0f);
	FixedStringPropertyData mGetCmd;
	FixedStringPropertyData mSetCmd;

	// controls
	UILabel*  mLabel;
	UISlider* mSlider;
};

//
//
//

//#define SELECT_HAS_LABEL

class SelectUILayoutNode : public UILayoutNode
{
public:
	const bool SelectsNoisy = false;

	// static
	static const char* Static_GetNodeName() { return "uiselect"; }

	// Reflectable
	virtual THash GetType() const override { return 'LSEL'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		#ifdef SELECT_HAS_LABEL
		_Add(data, "label",    &mText,     PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		#endif
		_Add(data, "selected", &mSelected, PropertyDef::Flag_ConfigIgnore);
		_Add(data, "enumCmd",  &mEnumCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "setCmd",   &mSetCmd,   PropertyDef::Flag_ConfigMandatory);
	}

	// UILLayoutNode
	SelectUILayoutNode()
		: UILayoutNode()
	{
		// our caller checks mIsDynamic, so we need to set it here (or ctor)
		mIsDynamic = true;
	}

	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		mSelect = uiFactory->CreateSelect();

		#ifdef SELECT_HAS_LABEL
		mLabel  = uiFactory->CreateLabel();

		#ifdef USE_BINDING
		PropertyBinding::Bind(this, &mText,  mLabel,  &mLabel->mLabel,  false);
		#endif
		#endif
	}
	
	virtual void CopyPropertiesToUIControls() override
	{
		mSelect->mOptions = mOptions;
		mSelect->mSelected = mSelected.Get();
	}

	virtual bool CopyUIControlsToProperties() override
	{
		int selected = mSelect->mSelected;
		mSelected = selected;

		// - indicate our control doesn't implement GetEventProperty(), 
		//   we'd like to send a message anyway
		//   and we won't be checking the message's mChagnedProperty (as it will be null)
		// - possibly we could instead handle this in UIEvent().
		//   the only current implementation is DeviceUILayoutNode, which *reads* the node
		//   though it would be entirely possible to write it instead,
		//   providing we move the mChangedProperty assert in UILayoutNode::Static_Control_Callback()
		return true;
	}

	virtual void Worker_Refresh() override
	{
		const char* cmd = mEnumCmd.Get();

		int selected = -1;
		std::vector<UISelect::Pair> options;
		bool ok = true;

		Exec::TStringArray lines;
		int ret = Exec::Run(cmd, !SelectsNoisy, &lines);
		if (ret == 0)
		{
			for(std::string& line : lines)
			{
				char* buf = const_cast<char*>(line.c_str()); // mmm tasty corruption

				if (strlen(buf))
				{
					char* last = buf + strlen(buf) -1;
					if (*last == '*')
					{
						*last = 0;
						selected = options.size();
					}

					char* delimit = strchr(buf, ',');
					char* text = buf;
					if (delimit)
					{
						*delimit = 0;
						text = delimit + 1;
					}

					UISelect::Pair pair;
					pair.mID = buf;
					pair.mText = text;
					options.push_back(pair);
				}
			}
		}
		else
			ok = false;

		if (options.size() && selected == -1)
			selected = 0; // concession to user error

		if (SelectsNoisy)
			printf("Selects: refresh: %s (selection %d) returned %d\n", cmd, selected, ok);

		// minimal lock to update locals
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);

			mSelected = selected;
			mOptions = options;
		}
	}

	virtual void Worker_Message(const UINodeMessage& message) override
	{
		int selected, numOptions;
		std::string param;
		bool validSelection;

		// minimal lock to fetch locals
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);

			selected = mSelected.Get();
			numOptions = (int)mOptions.size();

			validSelection = (selected >= 0 && selected < numOptions);
			if (validSelection)
				param = mOptions[selected].mID;
		}

		if (validSelection)
		{
			std::string cmd = mSetCmd.Get();
			cmd += " ";

			cmd += param; // TODO: do we need to quote this?

			if (SelectsNoisy == false)
				cmd += " > /dev/null";

			int ret = system(cmd.c_str());

			if (SelectsNoisy)
				printf("Selects: click: %s returned %d\n", cmd.c_str(), ret);

			// note: we'll leave the control state in the 'new' state and assume it worked
			// rather than Refresh()ing now
		}
		else
			printf("Selects: invalid selection %d (num=%d)", selected, numOptions);
	}

	// properties
	#ifdef SELECT_HAS_LABEL
	FixedStringPropertyData mText;
	#endif
	IntPropertyData         mSelected = IntPropertyData(-1); // TODO: presumably things like this don't need to be properties any more (unless we're able to bind them to the UIControl property)
	FixedStringPropertyData mEnumCmd;
	FixedStringPropertyData mSetCmd;
	// TODO: obviously this type is not represented as PropertyData so can't be bound
	// let's at least use the same type as the UIControl though
	std::vector<UISelect::Pair> mOptions;

	// controls
	#ifdef SELECT_HAS_LABEL
	UILabel*  mLabel;
	#endif
	UISelect* mSelect;
};

//
//
//

class ImageUILayoutNode : public UILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "uiimage"; }

	// Reflectable
	virtual THash GetType() const override { return 'LIMG'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "url",    &mURL,    PropertyDef::Flag_ConfigMandatory);
		_Add(data, "width",  &mWidth);
		_Add(data, "height", &mHeight);
	}

	// UILLayoutNode
	ImageUILayoutNode()
		: UILayoutNode()
	{
		// our caller checks mIsDynamic, so we need to set it here (or ctor)
		mIsDynamic = true;
	}

	~ImageUILayoutNode()
	{
		delete mStreamer;

		g_object_unref(mPixBuf);
	}

	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		mImage = uiFactory->CreateImage();

		std::string url = mURL.Get();
		char* host = const_cast<char*>(url.c_str());
		int port = 80;
		char* delimit = strchr(host, ':');
		if (delimit)
		{
			port = atoi(delimit + 1);
			*delimit = 0;
		}

		// having a known image size is good for layout and optimisation, less so for image quality
		int w = mWidth.Get();
		int h = mHeight.Get();
		const bool hasAlpha = false;
		const int bitsPerSample = 8;
		mPixBuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB, hasAlpha, bitsPerSample, w, h);
		gdk_pixbuf_fill(mPixBuf, 0xffffffff);

		mStreamer = new BufferMJPEG(MJPEG::HostInfo(host, port));
	}
	
	virtual void CopyPropertiesToUIControls() override
	{
		UIImage& uiImage = *mImage;
		uiImage.mPixBuf = mPixBuf;

		#if 0 // we don't have this concept currently
		if (!mDevice->mValid)
			return; // early out to avoid synchronous connection process blocking startup (it can block the first update instead ;P)
		#endif

		const bool processAllPendingFrames = true; // else we'll start lagging
		mStreamer->Update(processAllPendingFrames);
		size_t numBytes = 0;
		if (const char* jpeg = mStreamer->GetFrame(numBytes))
		{
			if (GdkPixbufLoader* loader = gdk_pixbuf_loader_new())
			{
				gboolean ok = gdk_pixbuf_loader_write(loader, (guint8*)jpeg, numBytes, NULL);
				gdk_pixbuf_loader_close(loader, NULL); // documentation says close before get_pixbuf

				if (ok)
				{
					if (GdkPixbuf* pixbuf = gdk_pixbuf_loader_get_pixbuf(loader))
					{
						int srcw = gdk_pixbuf_get_width (GDK_PIXBUF(pixbuf));
						int srch = gdk_pixbuf_get_height(GDK_PIXBUF(pixbuf));

						int dstw = gdk_pixbuf_get_width (GDK_PIXBUF(mPixBuf));
						int dsth = gdk_pixbuf_get_height(GDK_PIXBUF(mPixBuf));
						
						float scalex = (float)dstw / (float)srcw;
						float scaley = (float)dsth / (float)srch;

						if (!mReportedDimensions)
						{
							const char* url = mURL.Get();

							printf("Images: feed %s camera %dx%d\n", url, srcw, srch);
							mReportedDimensions = true;
						}

						gdk_pixbuf_scale(
							pixbuf, 
							mPixBuf, 
							0, 0,
							dstw, dsth,
							0, 0, 
							scalex, scaley, 
							GDK_INTERP_BILINEAR);

						//g_object_unref(pixbuf); // don't free the pixbuf, the loader owns it. free the loader instead
					}
				}
				g_object_unref(loader);
			}
		}
	}

	// properties
	static const int DefaultWidth  = 320;
	static const int DefaultHeight = 200;

	FixedStringPropertyData mURL;
	IntPropertyData         mWidth  = IntPropertyData(DefaultWidth);
	IntPropertyData         mHeight = IntPropertyData(DefaultHeight);

	// controls
	UIImage* mImage;

	// other
	BufferMJPEG* mStreamer = nullptr;
	GdkPixbuf* mPixBuf = nullptr; // TODO: #pixbuf obviously not very portable
	mutable bool mReportedDimensions = false;
};

//
// generic button/slider ui node which reads data from a {Source,Device} pair
// intent is this replaces DeviceLayoutNode
//

class DeviceUILayoutNode : public UILayoutNode, Refreshable
{
public:
	// static
	static const char* Static_GetNodeName() { return "uidevice"; }

	// Reflectable
	virtual THash GetType() const override { return 'LDEV'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
	}

	// UILayoutNode
	DeviceUILayoutNode()
		: UILayoutNode()
	{
	}
	~DeviceUILayoutNode()
	{
		if (mDevice) RefreshHandler::Static_RemoveDevice(mDevice);
		RefreshHandler::Static_RemoveRefreshable(this);

		// delete Refreshable::mDevice, set in CreateRefreshableDevice()
		delete mDevice;
	}

	// this needs to run
	// - not inside the ctor, or Load() as both are run during test init and legit init
	// - so we have this crufty function
	virtual bool Load(const HNode* hNode, const InitData& init) override
	{
		if (!UILayoutNode::Load(hNode, init))
			return false;

		// - this will go through the registered 'Source's, find one matching our node (which is going to be a problem cuz it'll clash)
		//   and use it to create a Device which can be a target for updates during Refresh
		// - it can actually create a SourceDevice or ReaderDevice, but we're expecting a SourceDevice
		// - the SourceDevice we created will be registered via refresh.AddSourceDevice()
		// - when a refresh completes it calls LiveDevice::Static_RefreshCompleted() with the results
		//   which updates any 'LiveDevice's then deletes the Device
		//   so we need to get something in first to catch ours
		const char* sourceName = hNode->GetValue("source");
		bool ok = CreateRefreshableDevice(this, sourceName, hNode, init.mRefresh); // set (our) Refreshable.mDevice
		return ok;
	}

	virtual void InternalCreateControls(UIFactory* uiFactory) override
	{
		mButton = uiFactory->CreateToggleButton();
		mButton->mEnabled = false;

		mSlider = uiFactory->CreateSlider();
		mSlider->mEnabled = false;

		DeviceFactory* factory = mDevice->mOwner;
		float sliderMin, sliderMax, sliderStep;
		if (factory->UI_GetSliderRanges(sliderMin, sliderMax, sliderStep))
		{
			mSlider->mMin.Set(sliderMin);
			mSlider->mMax.Set(sliderMax);
			mSlider->mStep.Set(sliderStep);
		}

		// we bind our properties to the control data, but tbh possibly we could bind directly from the Refreshable::mDevice
		#ifdef USE_BINDING
		BasicDevice* basicDevice = (BasicDevice*)mDevice;
		PropertyBinding::Bind(basicDevice, &basicDevice->mName,    mButton, &mButton->mLabel,   false);
		PropertyBinding::Bind(basicDevice, &basicDevice->mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
		PropertyBinding::Bind(basicDevice, &basicDevice->mValue,   mSlider, &mSlider->mValue,   USE_BINDING_BIDIRECTIONAL);
		if (PropertyData* suffixProperty = factory->UI_GetLabelSuffixPropertyFor(*mDevice))
			PropertyBinding::Bind(mDevice, suffixProperty, mButton, &mButton->mLabelSuffix, false);
		#endif
	}

	// afaics we don't need a Worker_Refresh() or to set mIsDynamic
	// we'll instead rely on getting our Refreshable callback called

	// Refreshable
	virtual void Refreshed()
	{
		// copy data from Device to properties
		// contextually, this is a BasicDevice, though really we should have some kind of rtti cast to confirm this
		BasicDevice* basicDevice = (BasicDevice*)mDevice;

		// enable things
		mButton->mEnabled = basicDevice->mValid;
		mSlider->mEnabled = basicDevice->mValid;

		// note that the bulk of our already updated by our caller calling our mDevice->RefreshFrom()
		// and then that triggering bindings to update our ui

		// since we don't set mIsDynamic, which would get us a Worker_Refresh() call [that we don't need]
		// it also means we didn't call RefreshHandler::AddUINode(this) so we won't get a call to Static_PostRefresh(this)
		// which would call our UINode::CopyUIControlToNative()
		// so we need to trigger a ui -> gtk update ourselves, which we can do here, as we're on the main thread
		CopyUIControlToNative(); // TODO: should use Static_PostRefresh() instead?
	}

	// we have options
	// - implement UIEvent(), forward the event to the DeviceFactory, 
	//   which means the message is processed on its own MessageQueue (sounds safest, also has a public accessor)
	// - implement Worker_Message and relay the message that way,
	//   but this will be executed on the UINodes queue
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override
	{
		// build a new DeviceMessage to pass to factory
		DeviceFactory* source = mDevice->mOwner;
		DeviceMessage* deviceMessage = new DeviceMessage(source); // remember to new, handler will delete
		deviceMessage->mDevice = mDevice;

		// remap from UIControl property to a Device property, per BasicDeviceUI::UIControlStateChangedUpdateDevice()
		BasicDevice* basicDevice = (BasicDevice*)mDevice;
		if (outMessage.mChangedProperty == &mButton->mPressed)
		{
			#ifdef USE_BINDING_BIDIRECTIONAL
			#else
			basicDevice->mEnabled = mButton->mPressed;
			#endif
			deviceMessage->mChangedProperty = &basicDevice->mEnabled;
		}
		else if (outMessage.mChangedProperty == &mSlider->mValue)
		{
			#ifdef USE_BINDING_BIDIRECTIONAL
			#else
			basicDevice->mValue = mSlider->mValue;
			#endif
			deviceMessage->mChangedProperty = &basicDevice->mValue;
		}
		else
			assert(false);
		ModifyDeviceMessage(*deviceMessage);
		assert(deviceMessage->mChangedProperty); // possibly we later support ModifyDeviceMessage() nulling this and skipping?
		source->QueueWorkerMessage(deviceMessage);

		// clear mChangedProperty, so caller won't attempt to relay message to our own handler
		outMessage.mChangedProperty = nullptr;
	}

	void ModifyDeviceMessage(DeviceMessage& message)
	{
		mDevice->mOwner->UI_ChangedDeviceProperty(*mDevice, message);
		//printf("device:%d button:%d\n", nestDevice->mEnabled.Get(), mButton->mPressed.Get());
	}

	// properties (none: we use ones from Device)

	// controls
	UIToggleButton* mButton;
	UISlider*       mSlider;
};

//
// UI Events
//

// DeviceFactory implementations manage a custom owner, our needs are fairly simple so just use a single one
class UINodeMessageHandler : public MessageHandler
{
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> sharedMessage, MessageWorkerData* workerData, float& outRequeueDelay)
	{
		Message* message = sharedMessage.get();
		UINodeMessage* nodeMessage = reinterpret_cast<UINodeMessage*>(message);
		assert(nodeMessage);
	
		UILayoutNode* node = nodeMessage->mNode;
		node->Worker_Message(*nodeMessage);
		assert(node->mLockCount);
		node->mLockCount--;

		return true; // TODO: see MessageHandler::Worker_HandleMessage() comment
	}
	virtual std::string Worker_Describe() const
	{
		// TODO: probably something like DeviceMessage::Describe()
		return "generic UINodeMessageHandler";
	}
} gUINodeMessageHandler;

void UILayoutNode::Static_Control_Callback(void* param, UIControl* control)
{
	// LiveDevice::Static_DeviceCommon(void* param, UIControl* control)
	if (gInCallback)
		return;

	UILayoutNode* uiNode = (UILayoutNode*)param;

	// void LiveDevice::ProcessEvent(UIControl* control)
	UINodeMessage* message = new UINodeMessage(&gUINodeMessageHandler);

	// read Gtk state into abstract UIState
	{
		std::lock_guard<std::recursive_mutex> lock(uiNode->mDataMutex);
		gUIMain->CopyNativeToUIControl(uiNode->mControls);
	}
	bool fudge = uiNode->CopyUIControlsToProperties(); // we could roll this into UIEvent, per DeviceUI::UIControlStateChangedUpdateDevice

	// set a default and check it wasn't null
	message->mNode = uiNode;
	message->mChangedProperty = control->GetEventProperty();
	assert(message->mChangedProperty != nullptr || fudge);

	// call event handler, which can adjust message however it likes, or null mChangedProperty
	uiNode->UIEvent(control, *message);

	uiNode->CopyUIControlToNative();

	if (message->mChangedProperty || fudge)
	{
		MessageWorker* worker = uiNode->mWorker;
		assert(worker);

		worker->QueueMessage(message);

		uiNode->mLockCount++;
	}
	else
	{
		// message was not queued, delete it
		delete message;
	}
}

//
// Controls
//

UIControl* UILayoutNode::CreateRootControl(UIMain* uiMain)
{
	UIFactory* uiFactory = uiMain->GetFactory();
	UIControl* box = uiFactory->CreateBoxContainer(EOrientation::Horizontal);

	// - i haven't attempted to do any of the things our CreateControls() does 
	//   to the root, as afaics they are redundant
	// - consequently, nothing has set a ControlCreatedHandler yet, so
	//   - our caller will have to add the returned UIControl to mControls[]
	//   - we don't need to call SetControlCreatedHandler(null) here
	return box;
}

bool UILayoutNode::CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls)
{
	UIFactory::CallbackData callbackData;
	callbackData.mCallbackFunction = Static_Control_Callback;
	callbackData.mCallbackParam = this;
	UIFactory* uiFactory = uiMain->GetFactory();
	uiFactory->PushCallbackData(callbackData);

	// helper so UIControls created during InternalCreateControls() get auto-added to mControls[]
	// particularly helpful for DeviceUI classes, which create a lot
	{
		uiFactory->SetControlCreatedHandler(this);

		InternalCreateControls(uiFactory);

		uiFactory->SetControlCreatedHandler(nullptr);
	}

	// remaining code was moved from UINodeLayoutNode::CreateControls():

#if 0	
	for(UIControl* control : mControls)
		outControls.push_back(control);
#else
	// add the controls we just created (ie. not the root) to outControls
	// we'll also AddChild() them, so they're ready to be parented to the UIFrame in the ApplyLayout() call
	UIBoxContainer::Setup setup;
	for(UIControl* control : mControls)
		if (control != mControls[0])
		{
			outControls.push_back(control);
			setup.AddChild(control);
		}
#endif

	// hacky update call, should be <somewhere else>
	// - UINode properties -> UIControl properties
#if 0	
	CopyUIControlToNative();
#else // afaics this is what LiveDevice did and this confusion would explain why we appeared to call the function twice
	CopyPropertiesToUIControls();
#endif
	// - ?
	uiMain->ApplyLayout(mControls);

	// new-style layout apply
	UIBoxContainer* root = (UIBoxContainer*)mControls[0];
	uiFactory->ContainerApply(*root, setup);

	// - UIControl properties -> GTK
	CopyUIControlToNative(); // (yes, it's odd this is called twice, but we do need some copy here)

	uiFactory->PopCallbackData();

	return true;
}

//
// Node creation
//
// goals
// - i don't want two sets of code, one checking types and another with the same checks
//   but also creating the appropriate type.
//   downside is that we need the 'bTest' logic per line
// - another option was just to 'new' the correct type, but leave it uninitialised.
//   this is also shorter, but has the downside that we wouldn't be consistently using CreateChild(),
//   as all other types are
// - for those reasons, the 'per-class' logic per line is clunky, but still preferable imo
// - since we call CreateChild<T>, it will call Load() on the class, which may fail.
//   in that case, everything will be cleaned up and we will return null -
//   but, critially, no other factory functions have to be aware of a class which we are responsible for
//   hence the seapration between SupportsName() and Create()
// - TODO: ideally these create methods would come last method in this cpp
//

bool UILayoutNode::Static_SupportsName(const HNode* hNode)
{
	UILayoutNode* dummy = nullptr;

	bool supported = Static_PrivateCreate(hNode, nullptr, nullptr, true, &dummy);
	assertm(!dummy, "Static_PrivateCreate() with bTest should not return an object");

	return supported;
}

UILayoutNode* UILayoutNode::Static_Create(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init)
{
	UILayoutNode* ret = nullptr;

	if (Static_PrivateCreate(hNode, parentLayoutNode, &init, false, &ret))
		return ret;

	return nullptr;
}

bool UILayoutNode::Static_PrivateCreate(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData* init, bool bTest, UILayoutNode** outChildNode)
{
	UILayoutNode* ret = nullptr;
	bool bRecognised = true;

	// if nothing else, we can macro this
	if (hNode->mName == LabelUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<LabelUILayoutNode>(hNode, *init);
	else if (hNode->mName == ButtonUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<ButtonUILayoutNode>(hNode, *init);
	else if (hNode->mName == ToggleButtonUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<ToggleButtonUILayoutNode>(hNode, *init);
	else if (hNode->mName == SliderUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<SliderUILayoutNode>(hNode, *init);
	else if (hNode->mName == SelectUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<SelectUILayoutNode>(hNode, *init);
	else if (hNode->mName == ImageUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<ImageUILayoutNode>(hNode, *init);
	/*else if (hNode->mName == NestDeviceUINode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<NestDeviceUINode>(hNode, *init);*/
	else if (hNode->mName == DeviceUILayoutNode::Static_GetNodeName())
		ret = bTest ? nullptr : parentLayoutNode->CreateChild<DeviceUILayoutNode>(hNode, *init);
	else
		bRecognised = false;

	if (bTest)
		return bRecognised;
	else if (ret)
	{
		// any remaining construction goes here
		ret->RegisterForRefresh(init->mRefresh);

		*outChildNode = ret;
		return true;
	}

	return false;
}
