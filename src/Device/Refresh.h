#pragma once
#include "common.h"
#include "Message/Message.h"

struct Device;
class  Source;
class  MessageWorker;
struct UINode;
class  RefreshThread;

struct RefreshMessage : Message
{
	RefreshMessage(MessageHandler* handler) : Message(handler) {}
	RefreshMessage() = delete;

	virtual bool ContentsCompatible(const Message& other) const override { return true; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "refresh"; }
};

/*struct Refreshable
{
	// hopefully temp way of identifying us for a callback
	// probably we pass this along with the AddRefreshable() call,
	// eg. we look up the source by name then, and make a map<Source*, Refreshable[]>
	// then there is less need to store the data here
	std::string mSourceName;
	std::string mDeviceName;

	virtual void Refreshed(Device* updatedDevice) = 0;
};*/
struct Refreshable
{
	Device* mDevice;
	virtual void Refreshed() = 0;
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
	void AddUINode(UINode* uiNode, const float updateFrequency);
	/*void AddRefreshable(Refreshable* refreshable);*/
	void AddRefreshable(Refreshable* refreshable, Source* source, const float updateFrequency);
	MessageWorker* GetWorker(const float updateFrequency);

	// called once per second
	static bool Static_Tick(const bool loggingEnabled);

private:
	bool Tick(const bool loggingEnabled);
	RefreshThread* FindOrCreateThreadForUpdateFrequency(float updateFrequency);

	std::vector<RefreshThread*> mThreads;
};
