#include "Device/Readers/Separators/Separators.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"

//
//
//

void SeparatorDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	SeparatorDevice* separatorDevice = (SeparatorDevice*)mDevice;
	EOrientation orient = (EOrientation)separatorDevice->mOrientation.Get();

	mSeparator = factory->CreateSeparator(orient);
	uiState.mControls.push_back(mSeparator);
}

//
//
//

Separators::Separators()
	: Reader("separator")
{
}

bool Separators::Read(const HNode& deviceNode, Device* device)
{
	SeparatorDevice* separatorDevice = (SeparatorDevice*)device;
	const char* orient = deviceNode.GetValue("orient");

	if (orient && !strcmp(orient, "horizontal"))
	{
		separatorDevice->mOrientation = EOrientation::Horizontal;
	}
	else
	{
		assertm(orient && !strcmp(orient, "vertical"), "%s: orientation not specified for invalid\n", orient);
		separatorDevice->mOrientation = EOrientation::Vertical;
	}

	return true;
}
