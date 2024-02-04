#pragma once
#include "common.h"
#include "worker.h"

// DeviceMessage
// - messages are produced by ui interaction with the Device
// - they are then queued with the Worker, to be later processed on its thread by the Handler (a derived DeviceFactory)
// - note: this derives Message, ie. Worker shouldn't be using the details here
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
			mEventType == otherDeviceMessage.mEventType;
	}

	virtual size_t GetSize() const override
	{
		return sizeof(*this);
	}

	virtual std::string Describe() const override
	{
		char a[256];
		switch(mEventType)
		{
		case Event::EnableClicked:
			sprintf(a, "%s", mEventParam.b ? "true" : "false");
			break;
		case Event::ValueChanged:
			sprintf(a, "%.02f", mEventParam.f);
			break;
		}
		return a;
	}

	MessageHandler* mHandler = nullptr;
	Device* mDevice;

	// conceptually private << probably store DeviceProperty here instead
	enum class Event
	{
		EnableClicked,
		ValueChanged,
	} mEventType;
	union { bool b; int i; float f; } mEventParam;
};
