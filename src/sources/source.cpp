#include "sources/source.h"
#include "util/ConfigFile.h"

Source::Source(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf, const char* sectionName)
	: mCurl(curl)
	, mSectionName(sectionName)
{
}

bool Source::HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	#ifdef MESSAGE_DEBUG		
	printf("in Source::HandleMessage()\n");
	#endif

	Message* messageRef = message.get();
	SourceMessage& sourceMessage = (SourceMessage&)*messageRef;
	return QueueCallback(sourceMessage, workerData);
}
