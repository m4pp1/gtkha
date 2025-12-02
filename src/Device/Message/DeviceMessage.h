#pragma once
#include "common.h"
#include "Message/Message.h"

struct Device;
struct PropertyData;

// DeviceMessage
// - messages are produced by ui interaction with the Device
// - they are then queued with the MessageWorker, to be later processed on its thread by the Handler (a derived DeviceFactory)
struct DeviceMessage : Message
{
	DeviceMessage(MessageHandler* handler) : Message(handler) {}
	DeviceMessage() = delete;

	virtual bool ContentsCompatible(const Message& other) const override
	{
		DeviceMessage& otherDeviceMessage = (DeviceMessage&)other;

		return
			mDevice == otherDeviceMessage.mDevice &&
			mChangedProperty == otherDeviceMessage.mChangedProperty;
			//mChangedPropID == otherDeviceMessage.mChangedPropID;
	}

	virtual size_t GetSize() const override
	{
		return sizeof(*this);
	}

	virtual std::string Describe() const override;

	Device* mDevice;

	#if 1
	PropertyData* mChangedProperty = nullptr; // fatal default: UIControlStateChangedUpdateDevice() did not set message.mChangedPropID
	static PropertyData* PropNone; // no message is required
	#else
	// (at one point :P) conceptually private
	int mChangedPropID = -1;

	static constexpr int PropID_Unset = -2; // fatal default: UIControlStateChangedUpdateDevice() did not set message.mChangedPropID
	static constexpr int PropID_None  = -1; // no message is required
	#endif
};
