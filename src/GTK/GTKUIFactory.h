#pragma once
#include "Device/UIControl.h"
#include "GTK/GTKUIControl.h"

GtkUIControl* CreateForUIControl(const UIControl* uiControl, const GtkGlobals& globals, int propertyID, bool gutterMode);
