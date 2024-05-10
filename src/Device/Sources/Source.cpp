#include "Device/Sources/Source.h"
#include "Device/Device.h"
#include "Device/Page.h"
#include "Util/ConfigFile.h"

Source::Source(const ConfigFile::Section& configSection)
	: BasicDeviceFactory()
	, mConfigSection(configSection)
{
}

Device* Source::CreateDeviceFromSection(const ConfigFile::Section& section, const Page* page, int column)
{
	const char* id = section.GetValue("id");
	const char* label = section.GetValue("label");

	if (id)
	{
		Device* device = CreateDevice();
		device->mIniID = id;
		device->Property(Prop_Name).SetString(label ? label : id);
		device->mPage = page;
		device->mColumn = column;
		return device;
	}
	else
	{
		return nullptr;
	}
}