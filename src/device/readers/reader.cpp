#include "device/readers/reader.h"

void Reader::LoadFromConfig(const ConfigFile& config, std::vector<ReaderDevice*>& outDevices)
{
	for(const ConfigFile::Section& section : config.GetSections())
	{
		if (section.m_name == mSectionName)
		{
            ReaderDevice* device = (ReaderDevice*)CreateDevice(); // TODO: shonky cast

            if (Read(section, device))
            {
                device->mHandler = this;
                assert(device->mPage != Page::Num);
                outDevices.push_back(device);
            }
		}
	}
}
