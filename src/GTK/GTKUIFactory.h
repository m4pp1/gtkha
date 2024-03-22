#pragma once
#include "UI/UIControl.h"
#include "GTK/GTKUIControl.h"

GtkUIControl* CreateForUIControl(const UIControl* uiControl, const GtkGlobals& globals, int propertyID);
