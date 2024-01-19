#include "device/sources/source.h"
#include "util/ConfigFile.h"

Source::Source(const ConfigFile& config, const char* sectionName)
	: mSectionName(sectionName)
{
}

void Source::CreateDevicesFromConfig(const ConfigFile& config, std::vector<Device*>& outDevices)
{
	if (const ConfigFile::Section* section = config.GetSection(mSectionName))
	{
		for(const ConfigFile::KeyValue& keyValue : section->m_keys)
		{
			const char* cKey = keyValue.m_key.c_str();
			assert(cKey);
			if (*cKey == '+')
			{
				int numChars = strlen(cKey);
				int col = 0;
				if (char* colStr = (char*)strrchr(cKey, ':'))
				{
					col = atoi(colStr + 1);
					numChars = (colStr - cKey);
				}

				std::string id(cKey + 1, numChars - 1);
				const std::string& label = 
					keyValue.m_value.size() ?
					keyValue.m_value :
					id;

				Device* device = CreateDevice();
				device->mHandler = this;
				device->mIniID = id;
				device->mPrettyName = label;
				device->mPage = GetPage();
				device->mColumn = col;
				outDevices.push_back(device);
			}
		}
	}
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
