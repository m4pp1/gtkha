#pragma once
#include "common.h"
#include "Device/DeviceFactory.h"

class BasicDeviceFactory : public DeviceFactory
{
public:
	static constexpr int Prop_Enabled      = BaseProp_Num + 0;
	static constexpr int Prop_Value        = BaseProp_Num + 1;
	static constexpr int BasicProp_Num     = BaseProp_Num + 2;

	BasicDeviceFactory()
	{
		mDefs.resize(BasicProp_Num);
		mDefs[Prop_Enabled] = PropertyDef("enabled", PropertyDef::EType::Bool);
		mDefs[Prop_Value]   = PropertyDef("value",   PropertyDef::EType::Float);
	}
};
