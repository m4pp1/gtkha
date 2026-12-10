#pragma once
#include <gtk/gtk.h>

namespace GTKUIHelpers
{
	void SetLabel(GtkWidget* label, const char* text);
	GtkCssProvider* CreateAndApplyProvider(GtkWidget* widget, const char* css);
	void VCentreLabel(GtkWidget* label, const char* fontDescription);
}
