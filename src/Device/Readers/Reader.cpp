#include "Device/Readers/Reader.h"

void Reader::CreateDevicesFromConfig(const ConfigFile& config, std::vector<Device*>& outDevices)
{
	for(const ConfigFile::Section& section : config.GetSections())
	{
		std::string sectionName;
		int column;
		Static_SplitName(section.m_name, sectionName, column);
		
		if (sectionName == mSectionName)
			if (Device* device = CreateDeviceFromSection(section, column))
				outDevices.push_back(device);
	}
}

void Reader::Static_SplitName(const std::string& sectionName, std::string& reader, int& column)
{
	size_t delimitIndex = sectionName.find_last_of(':');
	reader = sectionName.substr(0, delimitIndex);

	column = 0;
	if (delimitIndex != std::string::npos)
		column = atoi(sectionName.c_str() + delimitIndex + 1);
}

Device* Reader::CreateDeviceFromSection(const ConfigFile::Section& section, int column)
{
	Device* device = CreateDevice();

	device->mColumn = column;

	if (Read(section, device))
	{
		device->mPrettyName = device->mIniID;
		assert(device->mPage != nullptr);
	}
	else
	{
		delete device;
		device = nullptr;
	}

	return device;
}
