#pragma once
#include "common.h"
#include "UI/UIMain.h"
#include "UI/GTK/GTKUIFactory.h" // for GtkUIFactoryState, which avoids declaring it here, which felt weird

// this should be the only externally visible include
UIMain* CreateUIMain();
