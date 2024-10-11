#include "Device/Derived/Basic/Sources/Source.h"
#include "Device/BaseClasses/Device.h"
#include "Util/Config/HNode.h"

Source::Source(const char* name, const SecretsReader& secretsConfig)
	: DeviceFactory()
	, mName(name)
{
}

Device* Source::CreateDeviceFromHNode(const HNode& deviceNode)
{
	const char* id = deviceNode.GetValue("id");
	const char* label = deviceNode.GetValue("label");

	if (id)
	{
		Device* device = CreateDevice();
		device->mIniID = id;
		device->mName.Set(label ? label : id);
		return device;
	}
	else
	{
		return nullptr;
	}
}