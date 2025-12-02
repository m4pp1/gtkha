#pragma once
#include "common.h"

struct Reflectable;
struct PropertyData;

#define USE_BINDING
#define USE_BINDING_BIDIRECTIONAL true

// properties with bindings to other data, will update also that data when updated
namespace PropertyBinding
{
	void Done();

	void Bind(
		Reflectable* srcContainer, PropertyData* srcProperty, 
		Reflectable* dstContainer, PropertyData* dstProperty,
		const bool biDirectional);
	void Deleted(PropertyData* from);
	void Updated(PropertyData* from);
}
