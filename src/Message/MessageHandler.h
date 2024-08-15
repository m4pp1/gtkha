#pragma once
#include "common.h"
#include <memory>

struct Message;
struct MessageWorkerData;

class MessageHandler
{
public:
	virtual ~MessageHandler() {}

	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, MessageWorkerData& workerData, float& outRequeueDelay) = 0; // return 'handled', false=requeue in outRequeueDelay seconds
	virtual std::string Worker_Describe() const = 0;
};
