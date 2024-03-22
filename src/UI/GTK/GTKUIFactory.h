#pragma once
#include "UI/UIControl.h"
#include "UI/GTK/GTKUIControl.h"

GtkUIControl* CreateForUIControl(const UIControl* uiControl, const GtkGlobals& globals, int propertyID);
UIFactory* CreateGtkUIFactory();
