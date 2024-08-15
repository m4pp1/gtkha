#include "Device/DeviceFactory.h"
#include "Device/Device.h"
#include "Device/DeviceMessageWorkerData.h"

Device* DeviceFactory::CreateDevice()
{
	return new Device(this, mDefs);
}

void DeviceFactory::QueueWorkerMessage(Message* message)
{
	float sendDelay = GetSendDelay();

	assert(mWorker);
	mWorker->QueueMessage(message, sendDelay);
}

bool DeviceFactory::Worker_HandleMessage(std::shared_ptr<Message> sharedMessage, MessageWorkerData* workerData, float& outRequeueDelay)
{
	Message* message = sharedMessage.get();
	DeviceMessage* deviceMessage = reinterpret_cast<DeviceMessage*>(message);
	assert(deviceMessage);

	DeviceMessageWorkerData* deviceWorkerData = reinterpret_cast<DeviceMessageWorkerData*>(workerData);
	assert(deviceWorkerData);

	return Worker_HandleDeviceMessage(*deviceMessage, *deviceWorkerData, outRequeueDelay);
}
