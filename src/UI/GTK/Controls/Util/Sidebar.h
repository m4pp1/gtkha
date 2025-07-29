#pragma once
#include "common.h"
#include <gtk/gtk.h>

//
// GtkStackSidebar replacement
// - original is great, but it doesn't support icons and it's fiddly to set the sizes (requires child iteration to find the GtkLabel)
// - theoretically you can replace it's GtkListBoxRow's child GtkLabels, but in practice the GtkStack keeps backpointers to the widgets afaics
//   so removing them breaks it
//

struct Sidebar
{
	typedef std::map<GtkListBoxRow*, GtkWidget*> TRowToStackChild;

	static const int SidebarW = 120;
	static const int ButtonW = 100;
	static const int ButtonH = 60;

	GtkWidget* mRoot;
	GtkWidget* mListbox;
	TRowToStackChild mMap;

	static Sidebar* Static_Create();
	void AddRow(GtkWidget* stack, const char* pageName, const std::string& iconName);

	void SelectRowByWidget(GtkWidget* widget);

	static void Static_RowSelected(GtkListBox* listbox, GtkListBoxRow* row, gpointer userData);
};
