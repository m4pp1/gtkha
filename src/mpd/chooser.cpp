#include "mpd/chooser.h"
#include "mpd/mpd.h"

Chooser::Chooser(MPD& MPD)
    : mMPD(MPD)
{
}

void Chooser::Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, bool usePages)
{
    // https://stackoverflow.com/questions/66448916/how-do-i-change-the-text-size-of-a-gtklabel-using-gtk-label-set-attributes
    mAttrList = pango_attr_list_new();
    PangoFontDescription* font_desc = pango_font_description_new();
    pango_font_description_set_size(font_desc, 24 * PANGO_SCALE); // eg. 36
    PangoAttribute * attr = pango_attr_font_desc_new(font_desc);
    pango_attr_list_insert(mAttrList, attr);

    GtkIconSize iconSize = GTK_ICON_SIZE_DIALOG; // 48px
	if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		GtkWidget* home = gtk_button_new_from_icon_name("go-home", GTK_ICON_SIZE_DIALOG);
		gtk_container_add(GTK_CONTAINER(hbox), home);

		GtkWidget* path = gtk_label_new("a path goes here");
		gtk_box_pack_start(GTK_BOX(hbox), path, true, true, 5);

		GtkWidget* back = gtk_button_new_from_icon_name("go-up", GTK_ICON_SIZE_DIALOG);
		gtk_container_add(GTK_CONTAINER(hbox), back);

		gtk_container_add(GTK_CONTAINER(parent), hbox);
	}

	if (mScroll = gtk_scrolled_window_new(nullptr, nullptr))
	{
		// https://fossies.org/linux/gtk+/examples/listbox-dnd.c
		if (mListbox = gtk_list_box_new())
		{
            PopulateListbox();
			g_signal_connect(mListbox, "row-selected", G_CALLBACK(StaticRowSelected), this);

			gtk_container_add(GTK_CONTAINER(mScroll), mListbox);
		}
		gtk_box_pack_start(GTK_BOX(parent), mScroll, true, true, 5);
	}

	if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		GtkWidget* ok = gtk_button_new_with_label("Load");
		gtk_box_pack_start(GTK_BOX(hbox), ok, true, true, 5);

		gtk_container_add(GTK_CONTAINER(parent), hbox);
	}
}

void Chooser::RowSelected(GtkListBox* self, GtkListBoxRow* row, gpointer user_data)
{
    if (mInCallback == false)
    {
        mInCallback = true;
        printf("chooser: enter callback\n");

        int index = gtk_list_box_row_get_index(row);
        printf("chooser: selected %d\n", index);

        #if 1 // just recreate the listbox
        mRows.clear();

        gtk_container_remove(GTK_CONTAINER(mScroll), mListbox);
        mListbox = nullptr;

        // block copy of the code from Attach()
        if (mListbox = gtk_list_box_new())
        {
            g_signal_connect(mListbox, "row-selected", G_CALLBACK(StaticRowSelected), this);

            gtk_container_add(GTK_CONTAINER(mScroll), mListbox);
        }

        gtk_widget_set_visible(mListbox, true);
        #endif

        PopulateListbox();
        
        printf("chooser: leave callback\n");
        mInCallback = false;
    }
}

void Chooser::PopulateListbox()
{
    struct Dummy
    {
        static void Foo(GtkWidget* widget, gpointer data)
        {
            printf("- %p\n", widget);
        }
    };

    //gtk_list_box_select_row(GTK_LIST_BOX(mListbox), nullptr); // error fix?
    gtk_list_box_unselect_all(GTK_LIST_BOX(mListbox));

    printf("chooser: foreach before remove\n");
    gtk_container_foreach(GTK_CONTAINER(mListbox), Dummy::Foo, this);

    printf("chooser: remove\n");
    for(Row& row : mRows)
    {
        // remove the label from the row
        gtk_container_remove(GTK_CONTAINER(row.mRow), row.mLabel);
        // remove the row from the listbox
        gtk_container_remove(GTK_CONTAINER(mListbox), row.mRow);
    }
    mRows.clear();

    printf("chooser: foreach after remove\n");
    gtk_container_foreach(GTK_CONTAINER(mListbox), Dummy::Foo, this);

    printf("chooser: add\n");
    for(int i = 0; i < 4; ++i)
    {
        char a[64];
        sprintf(a, "%d list item", i);

        if (GtkWidget* rowWidget = gtk_list_box_row_new())
        {
            GtkWidget* labelWidget;
            if (labelWidget = gtk_label_new(a))
            {
                gtk_label_set_attributes(GTK_LABEL(labelWidget), mAttrList);
                gtk_container_add(GTK_CONTAINER(rowWidget), labelWidget);
            }

            gtk_list_box_insert(GTK_LIST_BOX(mListbox), rowWidget, -1);
            Row row;
            row.mRow = rowWidget;
            row.mLabel = labelWidget;
            mRows.push_back(row);

            gtk_widget_set_visible(labelWidget, true);
            gtk_widget_set_visible(rowWidget, true);

            if (!i)
            {
                // if we click on row 0, then this does fix errors
                gtk_list_box_select_row(GTK_LIST_BOX(mListbox), GTK_LIST_BOX_ROW(row.mRow));
            }

            printf("- added row %p\n", row);
        }
    }

    printf("chooser: foreach after add\n");
    gtk_container_foreach(GTK_CONTAINER(mListbox), Dummy::Foo, this);
}
