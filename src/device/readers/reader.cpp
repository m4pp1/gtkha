#include "device/readers/reader.h"

void Reader::CreateDevicesFromConfig(const ConfigFile& config, std::vector<Device*>& outDevices)
{
	for(const ConfigFile::Section& section : config.GetSections())
	{
		if (section.m_name == mSectionName)
		{
            Device* device = CreateDevice();
            device->mPage = Page::Num;
            device->mColumn = 1;

            if (Read(section, device))
            {
                device->mHandler = this;
                device->mPrettyName = device->mIniID;

                assert(device->mPage < Page::Num);
                outDevices.push_back(device);
            }
            else
                delete device;
		}
	}
}
