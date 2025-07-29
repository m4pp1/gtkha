#include "UI/GTK/Controls/Util/Sidebar.h"

Sidebar* Sidebar::Static_Create()
{
	Sidebar* sidebar = new Sidebar;

	GtkWidget* scroll = gtk_scrolled_window_new(nullptr, nullptr);

	// sidebar normally creates GtkStackSidebar -> GtkScrolledWindow -> GtkViewport -> GtkListBoxRow[] -> GtkLabel
	// currently i don't need it to scroll, so my code will be simpler
	// scrolled listbox (and associated listbox code) in chooser.cpp
	GtkWidget* listbox = gtk_list_box_new();
	g_signal_connect(listbox, "row_selected", G_CALLBACK(Static_RowSelected), sidebar);

	gtk_container_add(GTK_CONTAINER(scroll), listbox);

	sidebar->mRoot = scroll;
	sidebar->mListbox = listbox;

	gtk_widget_set_size_request(scroll, SidebarW, -1);

	return sidebar;
}

void Sidebar::AddRow(GtkWidget* stack, const char* pageName, const std::string& iconName)
{
	GtkWidget* stack_child = gtk_stack_get_child_by_name(GTK_STACK(stack), pageName);

	// add row
	GtkWidget* row = gtk_list_box_row_new();
	gtk_list_box_insert(GTK_LIST_BOX(mListbox), row, -1);

	// add something to the row
	// icons: https://www.manpagez.com/html/gtk/gtk-3.12.0/gtk3-Stock-Items.php
	// or apt install "gtk-3-examples" and run "gtk3-icon-browser"
	GtkWidget* widget;
	if (iconName.length())
		widget = gtk_image_new_from_icon_name(iconName.c_str(), GTK_ICON_SIZE_DIALOG);
	else
		widget = gtk_label_new(pageName);
	gtk_container_add(GTK_CONTAINER(row), widget);

	// set button size
	gtk_widget_set_size_request(widget, ButtonW, ButtonH);

	// connect listbox row_selected to our callback, userdata is the child
	mMap.emplace(GTK_LIST_BOX_ROW(row), stack_child);
}

void Sidebar::SelectRowByWidget(GtkWidget* widget)
{
	for(const std::pair<GtkListBoxRow*, GtkWidget*>& pair : mMap)
	{
		if (pair.second == widget)
		{
			gtk_list_box_select_row(GTK_LIST_BOX(mListbox), pair.first);
		}
	}
}

void Sidebar::Static_RowSelected(GtkListBox* listbox, GtkListBoxRow* row, gpointer userData)
{
	if (Sidebar* sidebar = (Sidebar*)userData)
	{
		GtkWidget* stack_child = sidebar->mMap[row];
		GtkWidget* stack = gtk_widget_get_parent(stack_child);

		gtk_stack_set_visible_child(GTK_STACK(stack), stack_child);
	}
}

