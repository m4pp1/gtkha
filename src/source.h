#pragma once
#include "common.h"
#include "worker.h"

class Curl;
class ConfigFile;

struct SourceMessage;

struct UIState
{
	bool mEnableButtonPressed;
	bool mValueButtonEnabled;
	float mValue;
	// only valid for UI_GetState
	std::string mText;
	float mMin = 0, mMax = 1, mStep = 0.1f; 
};

// Device instance
struct Device
{
	// unique identifiers, both should be set for commands, Source decides which to use
	int mIDInt;         // generally for ui
	std::string mIDStr; // generally for sending commands

	std::string mName;  // human readable name

	class Source* mSource;

	// TODO: abstract into DeviceFields
	bool mEnabled;
	float mValue;

	// synchronous fetch/update ui state
	// for updates
	// - current ui state is passed in
	// - you update device state
	// - then change anything in ui state which needs updating
	virtual void GetState(UIState& uiState) const = 0;
	virtual void EnabledClicked(UIState& uiState) = 0;
	virtual void ValueChanged(UIState& uiState) = 0;
	virtual void UpdateStateFrom(const Device& srcDevice)
	{
		mEnabled = srcDevice.mEnabled;
		mValue = srcDevice.mValue;
	}
};

// Source of Devices
class Source : public MessageHandler
{
public:
	Source(const ConfigFile& config, Curl& curl) : mCurl(curl) {}

	// these are populated from the ini during ctor
	const std::vector<std::string>& GetEnabledNames() const { return mEnabledNames; }
	bool IsEnabled(const std::string& findName) const
	{
		for(const std::string& name : mEnabledNames)
			if (name == findName)
				return true;
		return false;
	} 

	// synchronously populate list and fill data
	virtual void Populate(std::vector<Device*>& devices) = 0;

protected:
	friend class Worker;

	bool HandleMessage(std::shared_ptr<Message> message)
	{
		#ifdef MESSAGE_DEBUG		
		printf("in Source::HandleMessage()\n");
		#endif
		
		Message* messageRef = message.get();
		SourceMessage& sourceMessage = (SourceMessage&)*messageRef;
		return QueueCallback(sourceMessage);
	}

	// callback fired on worker thread
	virtual bool QueueCallback(struct SourceMessage& message) = 0;

	Curl& mCurl;
	std::vector<std::string> mEnabledNames;
};

//
struct SourceMessage : public Message
{
	virtual MessageHandler* GetHandler() override
	{
		return mSource;
	}

	virtual bool ContentsCompatible(const Message& other) const override
	{
		SourceMessage& otherSourceMessage = (SourceMessage&)other;

		return
			mSource == otherSourceMessage.mSource &&
			mDevice == otherSourceMessage.mDevice &&
			mEventType == otherSourceMessage.mEventType;
	}

	virtual size_t GetSize() const override
	{
		return sizeof(*this);
	}

	Source* mSource;
	Device* mDevice;
	int mEventType;
	union { bool b; int i; float f; } mEventParam;
};
