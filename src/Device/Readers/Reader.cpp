#include "Device/Readers/Reader.h"

void Reader::CreateDevicesFromConfig(const ConfigFile& config, std::vector<Device*>& outDevices)
{
	for(const ConfigFile::Section& section : config.GetSections())
	{
        size_t delimitIndex = section.m_name.find_last_of(':');
        std::string sectionName = section.m_name.substr(0, delimitIndex);

		if (sectionName == mSectionName)
		{
            Device* device = CreateDevice();

            int column = 0;
            if (delimitIndex != std::string::npos)
                column = atoi(section.m_name.c_str() + delimitIndex + 1);
            device->mColumn = column;

            if (Read(section, device))
            {
                device->mHandler = this;
                device->mPrettyName = device->mIniID;

                assert(device->mPage != nullptr);
                outDevices.push_back(device);
            }
            else
                delete device;
		}
	}
}
