#include "device/sources/source.h"
#include "util/ConfigFile.h"

Source::Source(const ConfigFile& config, const char* sectionName)
	: mSectionName(sectionName)
{
}

// TODO: this is a slightly pointless intermediary
bool Source::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	#ifdef MESSAGE_DEBUG		
	printf("in Source::HandleMessage()\n");
	#endif

	Message* messageRef = message.get();
	DeviceMessage& sourceMessage = (DeviceMessage&)*messageRef;
	return Worker_QueueCallback(sourceMessage, workerData);
}
