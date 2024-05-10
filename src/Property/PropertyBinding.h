#pragma once
#include "common.h"

class PropertyData;

#define USE_BINDING
#define USE_BINDING_BIDIRECTIONAL true

namespace PropertyBinding
{
    void Done();

    void Bind(PropertyData* From, PropertyData* To, const bool biDirectional);
    void Remove(PropertyData* From);

    void Updated(PropertyData* From);
}
