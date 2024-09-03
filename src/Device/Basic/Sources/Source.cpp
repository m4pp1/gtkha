#include "Device/Basic/Sources/Source.h"
#include "Device/Device.h"
#include "Device/Page.h"
#include "Util/Config/HNode.h"

Source::Source(const char* name, const SecretsReader& secretsConfig)
	: BasicDeviceFactory()
	, mName(name)
{
}

Device* Source::CreateDeviceFromHNode(const HNode& deviceNode, const Page* page, int column)
{
	const char* id = deviceNode.GetValue("id");
	const char* label = deviceNode.GetValue("label");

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