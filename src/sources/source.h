#pragma once
#include "common.h"
#include "worker.h"
#include "page.h"

class Curl;
class ConfigFile;
struct JsonBuf;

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
	typedef std::map<std::string, std::string> TEnabledMap;

	Source(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf, const char* sectionName);

	const char* GetName() const { return mSectionName; } // sneakily reusing section name as a source name

	// data populated from ini during ctor
	const std::string* GetFriendlyNameIfEnabled(const std::string& deviceName) const;
	const TEnabledMap& GetEnabledMap() const { return mEnabledMap; }
	const std::vector<std::string>& GetOrderedFriendlyNames() const { return mOrderedFriendlyNames; }

	// synchronously populate list and fill data
	virtual void Populate(JsonBuf& jsonBuf, std::vector<Device*>& devices) = 0;

	virtual Page GetPage() const = 0;

protected:
	friend class Worker;

	bool HandleMessage(std::shared_ptr<Message> message);

	// callback fired on worker thread
	virtual bool QueueCallback(struct SourceMessage& message, JsonBuf& jsonBuf) = 0;

	const char* mSectionName;
	Curl& mCurl;

private:
	TEnabledMap mEnabledMap;
	std::vector<std::string> mOrderedFriendlyNames;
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
