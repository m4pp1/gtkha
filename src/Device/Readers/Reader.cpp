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

	// unlike Source classes, where the device ids coming back from populate are not known in advance
	// (eg. a Light doesn't exist, or we have get more lights back than we explicitly requested),
	// we know a Reader class will always have some data, so we can assign the mIniIDs automatically
	device->mIniID = mSectionName + std::string("#") + std::to_string(mNextID);
	device->mPrettyName = device->mIniID;

	if (Read(section, device))
	{
		assert(device->mPage != nullptr);
		mNextID++;
	}
	else
	{
		delete device;
		device = nullptr;
	}

	return device;
}
