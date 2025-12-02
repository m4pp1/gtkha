#pragma once
#include "common.h"
#include "Property/PropertyDef.h"
#include "Message/MessageHandler.h"

class  Device;
class  DeviceUI;
struct DeviceMessage;
struct DeviceMessageWorkerData;
class  MessageWorker;
class  UIFactory;
class  UnitTests;

// DeviceFactory is responsible for setup/update of Devices
// - it shouldn't *keep* pointers to these, but may be passed pointers to do work on them
// - ie. all Device payload goes here
class DeviceFactory : public MessageHandler
{
public:
	virtual Device* CreateDevice() = 0;
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) = 0; // i don't like this, but something needs to couple the classes for now
	virtual const char* GetName() const = 0;
	virtual bool NeedsSyncUpdate() { return false; } // possibly a hack, if we could update factories at different frequencies we could improve this
	virtual float GetSendDelay() const { return 0.0f; }

	virtual std::string Worker_Describe() const override { return GetName(); }

	//v2: new interface used by BasicDeviceUILayoutNode to reduce need for specialization present in NestDeviceUI (clunky, but at least grouped)
	virtual bool UI_GetSliderRanges(float& outMin, float& outMax, float& outStep) const { return false; }
	virtual PropertyData* UI_GetLabelSuffixPropertyFor(Device& device) const { return nullptr; }
	virtual void UI_ChangedDeviceProperty(Device& device, DeviceMessage& message) const {}

	void SetWorker(MessageWorker* worker) { mWorker = worker; }
	MessageWorker* GetWorker() { return mWorker; } // really only intended for comparing Worker pointers, ideally anything else is abstracted
	void QueueWorkerMessage(Message* message);

protected:
	friend class UnitTests;

	// define old handler as final and proxy results onto a new specialised handler, (ie. this class is effectively a DeviceMessageHandler)
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, MessageWorkerData* workerData, float& outRequeueDelay) final;
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) = 0;

	MessageWorker* mWorker = nullptr; // keep the Worker* in the Factory, rather than the Device as the Factory (implements) the actual Handler
};
