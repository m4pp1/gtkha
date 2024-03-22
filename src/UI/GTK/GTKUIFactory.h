#pragma once
#include "UI/UIControl.h"
#include "UI/GTK/GTKUIControl.h"

UIFactory* CreateGtkUIFactory();
void SetUIFactoryGlobals(UIFactory* uiFactory, const GtkGlobals& globals);
