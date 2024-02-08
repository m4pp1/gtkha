#include "Device/DeviceMessage.h"
#include "Device/Device.h"

std::string DeviceMessage::Describe() const
{
    assert(mChangedPropID != -1);
    const DevicePropertyDef& def = mDevice->mPropertyDefs[mChangedPropID];
    const DevicePropertyData& data = mDevice->mPropertyData[mChangedPropID];

    char a[256];
    switch(def.GetType())
    {
    case DevicePropertyDef::EType::Bool:
        sprintf(a, "%s=%s", def.GetName(), data.GetBool() ? "true" : "false");
        break;
    case DevicePropertyDef::EType::Float:
        sprintf(a, "%s=%.02f", def.GetName(), data.GetFloat());
        break;
    }
    return a;
}
