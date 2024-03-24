#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUISeparator : public GtkUIControl
{
public:
	GtkUISeparator(const GtkUIFactoryState& globals, const UISeparator& uiState, EOrientation orientation)
		: GtkUIControl(globals, uiState)
	{
        GtkOrientation gtkOrient = 
            orientation == EOrientation::Horizontal ?
            GTK_ORIENTATION_HORIZONTAL :
            GTK_ORIENTATION_VERTICAL;

		GtkWidget* widget = gtk_separator_new(gtkOrient);

		mWidget = widget;
	}
};
