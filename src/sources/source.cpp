#include "sources/source.h"
#include "ConfigFile.h"
#include "jsonbuf.h"

Source::Source(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf, const char* sectionName)
	: mCurl(curl)
	, mSectionName(sectionName)
{
  if (const ConfigFile::Section* section = config.GetSection(sectionName))
    for(const ConfigFile::KeyValue& keyValue : section->m_keys)
    {
  		const char* cKey = keyValue.m_key.c_str();
  		assert(cKey);
  		if (*cKey == '+')
  		{
  			std::string id(cKey + 1);
  			const std::string& friendly = 
  				keyValue.m_value.size() ?
  				keyValue.m_value :
  				id;

  			mEnabledMap[id] = friendly;
  			mOrderedFriendlyNames.push_back(friendly);
  		}
    }
}

const std::string* Source::GetFriendlyNameIfEnabled(const std::string& deviceName) const
{
	TEnabledMap::const_iterator iter = mEnabledMap.find(deviceName);
	if (iter != mEnabledMap.end())
		return &iter->second;

	return nullptr;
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
