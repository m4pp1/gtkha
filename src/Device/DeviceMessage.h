#pragma once
#include "common.h"
#include "Message/Message.h"

class Device;

// DeviceMessage
// - messages are produced by ui interaction with the Device
// - they are then queued with the MessageWorker, to be later processed on its thread by the Handler (a derived DeviceFactory)
// - note: this derives Message, ie. MessageWorker shouldn't be using the details here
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
			mChangedPropID == otherDeviceMessage.mChangedPropID;
	}

	virtual size_t GetSize() const override
	{
		return sizeof(*this);
	}

	virtual std::string Describe() const override;

	MessageHandler* mHandler = nullptr;
	Device* mDevice;

	// (at one point :P) conceptually private
	int mChangedPropID = -1;

	static constexpr int PropID_Unset = -2; // fatal default: UIStateChanged() did not set message.mChangedPropID
	static constexpr int PropID_None  = -1; // no message is required
};
