#include "device/device.h"

void Device::GetUIState(UIState& uiState) const 
{
    UIButton& button = uiState.GetButton(Device::EPropID::Enabled);

    button.mVisible = true;
    button.mEnabled = mValid;
}
