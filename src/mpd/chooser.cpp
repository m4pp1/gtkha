#include "mpd/chooser.h"
#include "mpd/mpd.h"

Chooser::Chooser(MPD& MPD)
    : mMPD(MPD)
{
}

void row_selected(GtkListBox* self, GtkListBoxRow* row, gpointer user_data)
{
	int index = gtk_list_box_row_get_index(row);
	printf("selected %d\n", index);
}

void Chooser::Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, bool usePages)
{
	if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		// GTK_ICON_SIZE_DIALOG = 48px
		GtkWidget* home = gtk_button_new_from_icon_name("go-home", GTK_ICON_SIZE_DIALOG);
		gtk_box_pack_start(GTK_BOX(hbox), home, false, false, 5);

		GtkWidget* path = gtk_label_new("a path goes here");
		//gtk_widget_set_hexpand(path, true);
		gtk_box_pack_start(GTK_BOX(hbox), path, true, true, 5);

		GtkWidget* back = gtk_button_new_from_icon_name("go-up", GTK_ICON_SIZE_DIALOG);
		gtk_box_pack_start(GTK_BOX(hbox), back, false, false, 5);

		#if 0
		gtk_container_add(GTK_CONTAINER(hbox), home);
		gtk_container_add(GTK_CONTAINER(hbox), path); // expand
		gtk_container_add(GTK_CONTAINER(hbox), back);
		#else
		#endif

		gtk_container_add(GTK_CONTAINER(parent), hbox);
		//gtk_box_pack_start(GTK_BOX(parent), hbox, true, true, 5);
	}

	if (GtkWidget* scroll = gtk_scrolled_window_new(nullptr, nullptr))
	{
		// https://fossies.org/linux/gtk+/examples/listbox-dnd.c
		if (GtkWidget* listbox = gtk_list_box_new())
		{
			// https://stackoverflow.com/questions/66448916/how-do-i-change-the-text-size-of-a-gtklabel-using-gtk-label-set-attributes
			PangoAttrList* attrlist = pango_attr_list_new();
			PangoFontDescription* font_desc = pango_font_description_new();
			pango_font_description_set_size(font_desc, 24 * PANGO_SCALE); // eg. 36
			PangoAttribute * attr = pango_attr_font_desc_new(font_desc);
			pango_attr_list_insert(attrlist, attr);

			for(int i = 0; i < 64; ++i)
			{
				char a[64];
				sprintf(a, "%d list item", i);

				if (GtkWidget* row = gtk_list_box_row_new())
				{
					if (GtkWidget* label = gtk_label_new(a))
					{
						gtk_label_set_attributes(GTK_LABEL(label), attrlist);
						gtk_container_add(GTK_CONTAINER(row), label);
					}

					gtk_list_box_insert(GTK_LIST_BOX(listbox), row, -1);
				}
			}
			g_signal_connect(listbox, "row-selected", G_CALLBACK(row_selected), this);

			gtk_container_add(GTK_CONTAINER(scroll), listbox);
		}
		gtk_box_pack_start(GTK_BOX(parent), scroll, true, true, 5);
	}

	if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		GtkWidget* ok = gtk_button_new_with_label("Load");
		gtk_box_pack_start(GTK_BOX(hbox), ok, true, true, 5);

		gtk_container_add(GTK_CONTAINER(parent), hbox);
	}
}