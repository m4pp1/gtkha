#include "sources/source.h"
#include "ConfigFile.h"
#include "jsonbuf.h"

Source::Source(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf, const char* sectionName)
	: mCurl(curl)
	, mSectionName(sectionName)
{
  if (const ConfigFile::Section* section = config.GetSection(sectionName))
    for(const ConfigFile::KeyValue& keyValue : section->m_keys)
      if (keyValue.m_key == "add")
        mEnabledNames.push_back(keyValue.m_value);
}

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
