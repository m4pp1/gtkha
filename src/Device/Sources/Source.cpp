#include "Device/Sources/Source.h"
#include "Device/Device.h"
#include "Device/Page.h"
#include "Util/Config/LayoutReader.h"

Source::Source(const char* name, const SecretsReader& secretsConfig)
	: BasicDeviceFactory()
	, mName(name)
{
}

Device* Source::CreateDeviceFromSection(const LayoutReader& loader, const Page* page, int column)
{
	const char* id = loader.GetValue("id");
	const char* label = loader.GetValue("label");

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