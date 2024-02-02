#include "device/device.h"

void Device::GetUIState(UIState& uiState) const 
{
    uiState.mButton.mVisible = true;
    uiState.mButton.mEnabled = mValid;
}
