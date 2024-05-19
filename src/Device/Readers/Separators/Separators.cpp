#include "Device/Readers/Separators/Separators.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"

//
//
//

void SeparatorDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
    EOrientation orient = Property(Separators::Prop_Orient).GetEnum<EOrientation>();

	uiState.mControls.resize(Separators::Ctrl_Num);
	uiState.mControls[Separators::Ctrl_Separator] = factory->CreateSeparator(orient);
}

//
//
//

Separators::Separators()
	: Reader("separator")
{
	mDefs[Prop_Name].ClrFlagMask(PropertyDef::Flag_Mandatory);

	mDefs.resize(Prop_Num);
	mDefs[Prop_Orient] = PropertyDef("orient",  EOrientation::Horizontal, PropertyDef::Flag_Ignore); // ignore until we can read enums
}

bool Separators::Read(const ConfigFile::Section& section, Device* device)
{
	const char* orient = section.GetValue("orient");

	if (orient && !strcmp(orient, "horizontal"))
	{
		device->mPropertyData[Prop_Orient].SetEnum<EOrientation>(EOrientation::Horizontal);
	}
	else
	{
		assertm(orient && !strcmp(orient, "vertical"), "%s: orientation not specified for invalid\n", orient);
		device->mPropertyData[Prop_Orient].SetEnum<EOrientation>(EOrientation::Vertical);
	}

	return true;
}
