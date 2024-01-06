#pragma once
#include "common.h"
#include "worker.h"
#include "page.h"

#define LAZY_START // all data is populated by refresh, rather than having two populates

class  ConfigFile;

struct SourceMessage;

struct UIState
{
	bool mEnableButtonEnabled;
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
	int mIDInt;         		// legacy ui idenfifier (TODO: deprecate)
	std::string mIniID;			// identifier used in ini file, populate matches against this
	std::string mSourceID;	// identifier used to send messages (non-unique on hue, needs type)

	std::string mPrettyName;// human readable name from device

	class Source* mSource;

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
	virtual void EnabledClicked(UIState& uiState) = 0;
	virtual void ValueChanged(UIState& uiState) = 0;
};

// Source of Devices
class Source : public MessageHandler
{
public:
	typedef std::map<std::string, std::string> TEnabledMap;

	Source(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf, const char* sectionName);

	const char* GetName() const { return mSectionName; } // sneakily reusing section name as a source name

	// create Device of suitable type with uninitialised data
	// which will be filled in during a Populate() later
	virtual Device* CreateDevice() = 0;

	// synchronously populate list and fill data
	virtual void Populate(WorkerData& workerData, std::vector<Device*>& devices) = 0;

	virtual Page GetPage() const = 0;

protected:
	friend class Worker;

	virtual bool HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;

	// callback fired on worker thread
	virtual bool QueueCallback(struct SourceMessage& message, WorkerData& workerData) = 0;

	const char* mSectionName;
	Curl& mCurl;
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
