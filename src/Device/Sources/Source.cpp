#include "Device/Sources/Source.h"
#include "Device/Device.h"
#include "Device/Page.h"
#include "Util/ConfigFile.h"

Source::Source(const ConfigFile::Section& configSection)
	: BasicDeviceFactory()
	, mConfigSection(configSection)
	, mPage(nullptr)
{
	// TOOD: 
	// - we could extend this so device definitions can optionally specify their own "page"
	//   at which point this would become a default page
	// - we could make [page] definitions optional, and they auto-register 
	//   (needs support in Reader and its derived classes too)

	if (const char* pageName = mConfigSection.GetValue("page"))
		mPage = Page::Static_Find(pageName);

	if (!mPage)
	{
		printf("%s: section [%s] did not define a registered page\n", GetName());
		assert(mPage);
	}
}

void Source::CreateDevicesFromConfig(std::vector<Device*>& outDevices)
{
	for(const ConfigFile::KeyValue& keyValue : mConfigSection.m_keys)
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
			device->mIniID = id;
			device->mPrettyName = label;
			device->mPage = GetPage();
			device->mColumn = col;
			outDevices.push_back(device);
		}
	}
}
