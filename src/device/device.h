#pragma once
#include "common.h"
#include "device/control.h"
#include "worker.h"

struct DeviceMessage;
class  DeviceFactory;
struct Page;
struct UIState;

// Device has a number of DeviceProperty
// possibly we could separate the {name,type} from {value}
// since these are the same for every Device from a Source
class DeviceProperty
{
public:
	enum class EType { Bool, Float, Num };

	DeviceProperty() : mType(EType::Num) {}
	DeviceProperty(const char* name, const EType type)
		: mName(name)
		, mType(type)
	{
	}

	EType GetType() const { return mType; }

	void CopyDataFrom(const DeviceProperty& other)
	{
		assert(mType == other.mType);
		mData = other.mData;
	}

	void SetBool(bool enabled) { assert(mType==EType::Bool); mData.mEnabled = enabled; }
	bool GetBool() const { assert(mType==EType::Bool); return mData.mEnabled; }

	void SetFloat(float value) { assert(mType==EType::Float); mData.mValue = value; }
	float GetFloat() const { assert(mType==EType::Float); return mData.mValue; }

private:
	const char* mName;
	EType mType;
	union
	{
		bool mEnabled;
		float mValue;
	} mData;
};

typedef std::vector<DeviceProperty> TDeviceProperties;

// Device instance
// - goal is that this is purely data, which is manipulated by their Owner
// - ui virtuals are the exception, possibly they move out later though there is some coupling with the data
struct Device
{
	//
	// constant data, set at startup
	//

	// unique identifiers, both should be set for commands, Source decides which to use
	int mIDInt;				// legacy ui idenfifier (TODO: deprecate)
	std::string mIniID;		// identifier used in ini file, populate matches against this
	std::string mSourceID;	// identifier used to send messages (non-unique on hue, needs type)

	std::string mPrettyName;// human readable name from device

	const Page* mPage = nullptr;
	static const int MaxColumns = 2;
	int mColumn = 0;

	DeviceFactory* mHandler = nullptr; // TODO: mOwner

	//
	// dynamic data
	//

	TDeviceProperties mProperties;

	enum class EPropID
	{
		Enabled,
		Value,
		Num,
	};
	bool mValid = false;

	Device()
	{
		mProperties.resize((int)EPropID::Num);
		mProperties[(int)EPropID::Enabled] = DeviceProperty("enabled", DeviceProperty::EType::Bool);
		mProperties[(int)EPropID::Value] = DeviceProperty("value", DeviceProperty::EType::Float);
	}

	void SetBoolProperty(EPropID propID, bool value) { mProperties[(int)propID].SetBool(value); }
	bool GetBoolProperty(EPropID propID) const { return mProperties[(int)propID].GetBool(); }

	void SetFloatProperty(EPropID propID, float value) { mProperties[(int)propID].SetFloat(value); }
	float GetFloatProperty(EPropID propID) const { return mProperties[(int)propID].GetFloat(); }

	//
	// refresh mechanism
	//

	virtual void RefreshFrom(const Device& srcDevice)
	{
		mIDInt = srcDevice.mIDInt;
		mIniID = srcDevice.mIniID;
		mSourceID = srcDevice.mSourceID;
		mPrettyName = srcDevice.mPrettyName;
		mPage = srcDevice.mPage;
		mColumn = srcDevice.mColumn;
		mValid = true;

		for(size_t i = 0; i < mProperties.size(); ++i)
			mProperties[i].CopyDataFrom(srcDevice.mProperties[i]);
	}

	//
	// synchronous fetch/update ui state
	// for updates
	// - current ui state is passed in
	// - you update device state
	// - then change anything in ui state which needs updating
	//
	
	virtual void GetUIState(UIState& uiState) const;
	virtual void EnabledClicked(UIState& uiState, DeviceMessage& message) = 0;
	virtual void ValueChanged(UIState& uiState, DeviceMessage& message) = 0;
};

// DeviceFactory is responsible for setup/update of Devices
// - it shouldn't *keep* pointers to these, but may be passed pointers to do work on them
// - ie. all Device payload goes here
class DeviceFactory : public MessageHandler
{
public:
	DeviceFactory() {}

	// create Device of suitable type with uninitialised data
	virtual Device* CreateDevice() = 0; // TODO: public CreateDevice() which calls internal virtual version and sets device->mHandler
};

// DeviceMessage
// - messages are produced by ui interaction with the Device
// - they are then queued with the Worker, to be later processed on its thread by the Handler (a derived DeviceFactory)
// - note: this derives Message, ie. Worker shouldn't be using the details here
// TODO: storing the Handler in the Message also seems weird
struct DeviceMessage : public Message
{
	virtual MessageHandler* GetHandler() override
	{
		return mHandler;
	}

	virtual bool ContentsCompatible(const Message& other) const override
	{
		DeviceMessage& otherDeviceMessage = (DeviceMessage&)other;

		return
			mHandler == otherDeviceMessage.mHandler &&
			mDevice == otherDeviceMessage.mDevice &&
			mEventType == otherDeviceMessage.mEventType;
	}

	virtual size_t GetSize() const override
	{
		return sizeof(*this);
	}

	virtual std::string Describe() const override
	{
		char a[256];
		switch(mEventType)
		{
		case Event::EnableClicked:
			sprintf(a, "%s", mEventParam.b ? "true" : "false");
			break;
		case Event::ValueChanged:
			sprintf(a, "%.02f", mEventParam.f);
			break;
		}
		return a;
	}

	MessageHandler* mHandler = nullptr;
	Device* mDevice;

	// conceptually private << probably store DeviceProperty here instead
	enum class Event
	{
		EnableClicked,
		ValueChanged,
	} mEventType;
	union { bool b; int i; float f; } mEventParam;
};

// representation of state for use in Device methods
// these tend to be created on the stack, rather than being owned by a Device (which might be preferable)
struct UIState
{
	#if 0
	UIState(const TDeviceProperties& properties)
	{
		for(const DeviceProperty& property : properties)
			mControls.push_back(CreateControlForProperty(property));
	}

	~UIState()
	{
		for(UIControl* control : mControls)
			delete control;
	}

	UIControl* CreateControlForProperty(const DeviceProperty& property)
	{
		switch(property.GetType())
		{
		case DeviceProperty::EType::Bool:
			return new UIButton;
		case DeviceProperty::EType::Float:
			return new UISlider;
		}
		assert(false);
		return nullptr;
	}

	// since we have a hierarchy of UIControl classes, we need to use pointers
	std::vector<UIControl*> mControls;
	#else
	// since we're just storing some concrete UIControl-derived types here
	// rather than trying to manage them in an abstract array,
	// we need some way to reolve the data later; add UIControl::mID and set them here
	enum class ControlID
	{
		Button,
		Slider,
	};
	UIState()
	{
		mButton.mID = (int)ControlID::Button;
		mSlider.mID = (int)ControlID::Slider;
	}

	UIButton mButton;
	UISlider mSlider;
	#endif
};
