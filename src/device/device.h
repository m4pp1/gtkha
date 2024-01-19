#pragma once
#include "common.h"
#include "worker.h"

#define LAZY_START // all data is populated by refresh, rather than having two populates

struct DeviceMessage;
class  DeviceFactory;

struct UIState
{
	bool mEnableButtonEnabled;
	bool mEnableButtonPressed;

	bool mValueSliderEnabled;
	bool mValueSliderVisible;
	float mValue;
	// only valid for UI_GetState
	std::string mText;
	float mMin = 0, mMax = 1, mStep = 0.1f; 
};

// Device instance
struct Device
{
	// unique identifiers, both should be set for commands, Source decides which to use
	int mIDInt;				 		// legacy ui idenfifier (TODO: deprecate)
	std::string mIniID;			// identifier used in ini file, populate matches against this
	std::string mSourceID;	// identifier used to send messages (non-unique on hue, needs type)

	std::string mPrettyName;// human readable name from device

	static const int MaxColumns = 2;
	int mColumn = 0;

	DeviceFactory* mHandler = nullptr; // TODO: mOwner

	bool mValid = false;

	// TODO: abstract into DeviceFields
	bool mEnabled;
	float mValue;

	virtual void RefreshFrom(const Device& srcDevice)
	{
		#ifdef LAZY_START
		mIDInt = srcDevice.mIDInt;
		mIniID = srcDevice.mIniID;
		mSourceID = srcDevice.mSourceID;
		mPrettyName = srcDevice.mPrettyName;
		mColumn = srcDevice.mColumn;
		mValid = true;
		#endif

		mEnabled = srcDevice.mEnabled;
		mValue = srcDevice.mValue;
	}
	// synchronous fetch/update ui state
	// for updates
	// - current ui state is passed in
	// - you update device state
	// - then change anything in ui state which needs updating
	virtual void GetUIState(UIState& uiState) const { uiState.mEnableButtonEnabled = mValid; }
	virtual void EnabledClicked(UIState& uiState, DeviceMessage& message) = 0;
	virtual void ValueChanged(UIState& uiState, DeviceMessage& message) = 0;
};

class DeviceFactory : public MessageHandler
{
public:
	DeviceFactory() {}

	// create Device of suitable type with uninitialised data
	virtual Device* CreateDevice() = 0; // TODO: public CreateDevice() which calls internal virtual version and sets device->mHandler
};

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

	MessageHandler* mHandler = nullptr;
	Device* mDevice;

	// conceptually private
	enum class Event
	{
		EnableClicked,
		ValueChanged,
	} mEventType;
	union { bool b; int i; float f; } mEventParam;
};
