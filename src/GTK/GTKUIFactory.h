#pragma once
#include "Device/UIControl.h"
#include "GTK/GTKUIControl.h"

GtkUIControl* CreateForUIControl(const UIControl* uiControl, const GtkGlobals& globals, int row, int col, int propertyID, bool gutterMode);
