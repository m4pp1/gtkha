#include "Device/Readers/Reader.h"

void Reader::Static_SplitName(const std::string& sectionName, std::string& reader, int& column)
{
	size_t delimitIndex = sectionName.find_last_of(':');
	reader = sectionName.substr(0, delimitIndex);

	column = 0;
	if (delimitIndex != std::string::npos)
		column = atoi(sectionName.c_str() + delimitIndex + 1);
}

Device* Reader::CreateDeviceFromSection(const ConfigFile::Section& section, const Page* page, int column)
{
	Device* device = CreateDevice();

	device->mColumn = column;

	// unlike Source classes, where the device ids coming back from populate are not known in advance
	// (eg. a Light doesn't exist, or we have get more lights back than we explicitly requested),
	// we know a Reader class will always have some data, so we can assign the mIniIDs automatically
	device->mIniID = mSectionName + std::string("#") + std::to_string(mNextID);
	device->mPropertyData[Prop_Name].SetString(device->mIniID);
	device->mPage = page;

	if (Read(section, device))
	{
		mNextID++;
	}
	else
	{
		delete device;
		device = nullptr;
	}

	return device;
}
