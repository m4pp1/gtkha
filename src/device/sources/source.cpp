#include "device/sources/source.h"
#include "device/page.h"
#include "util/ConfigFile.h"

Source::Source(const ConfigFile& config, const char* sectionName)
	: mSectionName(sectionName)
	, mPage(nullptr)
{
	// TOOD: 
	// - we could extend this so device definitions can optionally specify their own "page"
	//   at which point this would become a default page
	// - we could make [page] definitions optional, and they auto-register 
	//   (needs support in Reader and its derived classes too)

	if (const ConfigFile::Section* section = config.GetSection(sectionName))
		if (const char* pageName = section->GetValue("page"))
			mPage = Page::Static_Find(pageName);

	if (!mPage)
	{
		printf("Source with section name [%s] did not define a registered page\n", sectionName);
		assert(mPage);
	}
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
	printf("Msg: Source::HandleMessage()\n");
	#endif

	Message* messageRef = message.get();
	DeviceMessage& sourceMessage = (DeviceMessage&)*messageRef;
	return Worker_QueueCallback(sourceMessage, workerData);
}
