#include "sources/source.h"
#include "jsonbuf.h"

bool Source::IsEnabled(const std::string& findName) const
{
	for(const std::string& name : mEnabledNames)
		if (name == findName)
			return true;
	return false;
} 

bool Source::HandleMessage(std::shared_ptr<Message> message)
{
	#ifdef MESSAGE_DEBUG		
	printf("in Source::HandleMessage()\n");
	#endif

	JsonBuf jsonBuf;
	Message* messageRef = message.get();
	SourceMessage& sourceMessage = (SourceMessage&)*messageRef;
	return QueueCallback(sourceMessage, jsonBuf);
}
