#pragma once
#include "common.h"
#include "Message/Message.h"

struct Device;
class  Source;
class  MessageWorker;
struct UILayoutNode;
class  RefreshThread;

struct RefreshMessage : Message
{
	RefreshMessage(MessageHandler* handler) : Message(handler) {}
	RefreshMessage() = delete;

	virtual bool ContentsCompatible(const Message& other) const override { return true; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "refresh"; }
};

class DeviceRefreshable
{
public:
	void SetDevice(Device* device) { mDevice = device; }

	virtual void RefreshStarted() = 0;
	virtual void RefreshComplete(const std::vector<Device*>& results, bool applyResults) = 0;

protected:
	Device* mDevice = nullptr;
};

class RefreshHandler
{
public:
	static const float DefaultUpdateFrequency;
	static bool Debug_PerFrameLogging;
	static bool Debug_OnlyStateChangeLogging;
	static bool Debug_OnlyQueueLogging;

	RefreshHandler();

	static void Static_StopWorkers() { gRefreshHandler->StopWorkers(); }
	void StopWorkers();
	~RefreshHandler();

	// Device registration
	//void AddSourceDevice(Device* sourceDevice, Source* source, const float updateFrequency); // TODO: remove me, currently needed for SetWorker() call
	void AddUINode(UILayoutNode* uiNode, const float updateFrequency);
	void AddDeviceRefreshable(DeviceRefreshable* refreshable, Source* source, const float updateFrequency);

	// Unregistration
	//static void Static_RemoveDevice(Device* item) { gRefreshHandler->RemoveDevice(item); }
	static void Static_RemoveUINode(UILayoutNode* item) { gRefreshHandler->RemoveUINode(item); }
	static void Static_RemoveRefreshable(DeviceRefreshable* item) { gRefreshHandler->RemoveDeviceRefreshable(item); }
	//void RemoveDevice(Device* device);
	void RemoveUINode(UILayoutNode* uiNode);
	void RemoveDeviceRefreshable(DeviceRefreshable* refreshable);

	MessageWorker* GetWorker(const float updateFrequency);

	// called once per second
	static bool Static_Tick(float deltaSecs);

private:
	bool Tick(float deltaSecs);
	RefreshThread* FindOrCreateThreadForUpdateFrequency(float updateFrequency);

	static RefreshHandler* gRefreshHandler;
	std::vector<RefreshThread*> mThreads;
};
