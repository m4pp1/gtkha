#include "Device/Readers/Separators/Separators.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"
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
	mDefs.resize(Prop_Num);
	mDefs[Ctrl_Separator] = DevicePropertyDef("orient",  DevicePropertyDef::EType::Enum);
}

bool Separators::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label = section.GetValue("label");
	const char* page = section.GetValue("page");
	const char* orient = section.GetValue("orient");

	if (label && page)
	{
		device->mIniID = label; // TODO: this is needlessly confusing, this is an id, not a label #IsItALabel
		device->mPage = Page::Static_Find(page);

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
    else
        assert(false);

	return false;
}
