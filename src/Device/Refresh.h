#pragma once
#include "common.h"
#include "Message/Message.h"

struct Device;
class  Source;
class  RefreshThread;

struct RefreshMessage : Message
{
	RefreshMessage(MessageHandler* handler) : mHandler(handler) { assert(handler); }

	virtual MessageHandler* GetHandler() override { return mHandler; }
	virtual bool ContentsCompatible(const Message& other) const override { return true; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "refresh"; }

	MessageHandler* mHandler = nullptr;
};

class RefreshHandler
{
public:
	static const float DefaultUpdateFrequency;

	RefreshHandler();
	~RefreshHandler();

	// Device registration
	void AddSourceDevice(Device* sourceDevice, Source* source, const float updateFrequency);
	void AddReaderDevice(Device* readerDevice, const float updateFrequency);

	// called once per second
	static bool Static_Tick(const bool loggingEnabled);

private:
	bool Tick(const bool loggingEnabled);
	RefreshThread* FindOrCreateThreadForUpdateFrequency(float updateFrequency);

	std::vector<RefreshThread*> mThreads;
};
