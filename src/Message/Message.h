#pragma once
#include "common.h"

class MessageHandler;

struct Message
{
	virtual ~Message();

	virtual MessageHandler* GetHandler() = 0;
	virtual bool ContentsCompatible(const Message& other) const = 0;
	virtual size_t GetSize() const = 0;
	virtual std::string Describe() const = 0;
};
