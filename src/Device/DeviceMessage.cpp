#include "Device/DeviceMessage.h"
#include "Device/Device.h"

std::string DeviceMessage::Describe() const
{
	assert(mChangedPropID != -1);
	const PropertyDef& def = mDevice->mPropertyDefs[mChangedPropID];
	const PropertyData& data = mDevice->mPropertyData[mChangedPropID];

	char a[256];
	switch(def.GetType())
	{
	case PropertyDef::EType::Bool:
		sprintf(a, "%s=%s", def.GetName(), data.GetBool() ? "true" : "false");
		break;
	case PropertyDef::EType::Float:
		sprintf(a, "%s=%.02f", def.GetName(), data.GetFloat());
		break;
	}
	return a;
}
