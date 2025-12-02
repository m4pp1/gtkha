#include "Device/Message/DeviceMessage.h"
#include "Device/Base/Device.h"

PropertyData* DeviceMessage::PropNone = (PropertyData*)(4); // no message is required

std::string DeviceMessage::Describe() const
{
	assert(mChangedProperty);

    const PropertyDef& def = *mDevice->GetPropDefFor(mChangedProperty);
	const PropertyData& data = *mChangedProperty;

	char a[256];
	switch(def.mType)
	{
	case PropertyType::Bool:
		{
			const BoolPropertyData& boolData = (const BoolPropertyData&)data;
			sprintf(a, "%s=%s", def.mName, boolData.mValue ? "true" : "false");
		}
		break;
	case PropertyType::Float:
		{
			const FloatPropertyData& floatData = (const FloatPropertyData&)data;
			sprintf(a, "%s=%.02f", def.mName, floatData.mValue);
		}
		break;
	}
	return a;
}
