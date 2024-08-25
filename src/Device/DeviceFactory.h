#pragma once
#include "common.h"
#include "Property/PropertyDef.h"
#include "Message/MessageHandler.h"

class  Device;
class  DeviceUI;
struct DeviceMessage;
struct DeviceMessageWorkerData;
class  MessageWorker;
class  UnitTests;

// DeviceFactory is responsible for setup/update of Devices
// - it shouldn't *keep* pointers to these, but may be passed pointers to do work on them
// - ie. all Device payload goes here
class DeviceFactory : public MessageHandler
{
public:
	static constexpr int Prop_Name    = 0;
	static constexpr int Prop_SizeX   = 1;
	static constexpr int Prop_SizeY   = 2;
	static constexpr int BaseProp_Num = 3; // tbh easily confused with BasicProp_Num

	DeviceFactory()
	{
		mDefs.resize(BaseProp_Num);
		mDefs[Prop_Name] = PropertyDef("label", "", PropertyDef::Flag_Mandatory | PropertyDef::Flag_ParseText); // TODO: text is 'label' for legacy reasons. decide on either Name or label
		mDefs[Prop_SizeX] = PropertyDef("sizex", -1);
		mDefs[Prop_SizeY] = PropertyDef("sizey", -1);

		// note: derived classes will resize() and add properties after, but ours will remain in the array
	}

	Device* CreateDevice();
	virtual DeviceUI* CreateDeviceUI(Device* device) = 0; // i don't like this, but something needs to couple the classes for now
	virtual const char* GetName() const = 0;
	virtual bool NeedsSyncUpdate() { return false; } // possibly a hack, if we could update factories at different frequencies we could improve this
	virtual float GetSendDelay() const { return 0.0f; }

	virtual std::string Worker_Describe() const override { return GetName(); }

	void SetWorker(MessageWorker* worker) { mWorker = worker; }
	MessageWorker* GetWorker() { return mWorker; } // really only intended for comparing Worker pointers, ideally anything else is abstracted
	void QueueWorkerMessage(Message* message);

protected:
	friend class UnitTests;

	// define old handler as final and proxy results onto a new specialised handler, (ie. this class is effectively a DeviceMessageHandler)
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, MessageWorkerData* workerData, float& outRequeueDelay) final;
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) = 0;

	TDevicePropertyDefArray mDefs;
	MessageWorker* mWorker = nullptr; // keep the Worker* in the Factory, rather than the Device as the Factory (implements) the actual Handler
};
