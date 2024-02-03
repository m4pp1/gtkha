#include "device/device.h"

void Device::GetUIState(UIState& uiState) const 
{
    UIButton& button = uiState.GetButton(Device::EPropID::Enabled);

    button.mVisible = true;
    button.mEnabled = mValid;

    // set a sensible default, so the caller doesn't need to do that first.
    // by initializing it in the base class, derived types have the opportunity of adding suffixes etc
    // ultiamtely: the first Button or Label (should that become a thing) should be auto-initialized instead
    button.mLabel = mPrettyName;
}
