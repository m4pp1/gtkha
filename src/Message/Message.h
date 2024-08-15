#pragma once
#include "common.h"

class MessageHandler;

// when we create messages, we always know what the handler is
// so this doesn't warrant anything fancy
struct Message
{
	Message(MessageHandler* handler) : mHandler(handler) { assert(handler); }
	Message() = delete; // deny use of default constructor
	virtual ~Message();

	virtual bool ContentsCompatible(const Message& other) const = 0;
	virtual size_t GetSize() const = 0;
	virtual std::string Describe() const = 0;

	MessageHandler* mHandler;
};
