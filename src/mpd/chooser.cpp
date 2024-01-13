#include "mpd/chooser.h"
#include "mpd/mpd.h"

constexpr bool gChooserDebug = false;

Chooser::Chooser(MPD& MPD)
    : mMPD(MPD)
{
    mHomePath = "/mnt/music"; // TODO: ini
    mCurrPath = MPD.GetLastFolder();
    if (!mCurrPath.length())
        mCurrPath="/";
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
		if (mHomeButton = gtk_button_new_from_icon_name("go-home", GTK_ICON_SIZE_DIALOG))
        {
            g_signal_connect(mHomeButton, "clicked", G_CALLBACK(StaticButtonPressed), this);
            gtk_container_add(GTK_CONTAINER(hbox), mHomeButton);
        }

		mPathWidget = gtk_label_new("a path goes here");
        gtk_label_set_ellipsize(GTK_LABEL(mPathWidget), PANGO_ELLIPSIZE_START);
        gtk_widget_set_hexpand(mPathWidget, false);        
		gtk_box_pack_start(GTK_BOX(hbox), mPathWidget, true, true, 5);

		if (mUpButton = gtk_button_new_from_icon_name("go-up", GTK_ICON_SIZE_DIALOG))
        {
            g_signal_connect(mUpButton, "clicked", G_CALLBACK(StaticButtonPressed), this);
		    gtk_container_add(GTK_CONTAINER(hbox), mUpButton);
        }

		gtk_container_add(GTK_CONTAINER(parent), hbox);
	}

	if (mScroll = gtk_scrolled_window_new(nullptr, nullptr))
	{
        mInCallback = true;
        PopulateListbox();
        mInCallback = false;

        if (GtkWidget* scroll = gtk_scrolled_window_get_vscrollbar(GTK_SCROLLED_WINDOW(mScroll)))
            gtk_widget_set_size_request(scroll, 50, -1); 

		gtk_box_pack_start(GTK_BOX(parent), mScroll, true, true, 5);
	}

	if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		if (mLoadButton = gtk_button_new_with_label("Load"))
        {
            g_signal_connect(mLoadButton, "clicked", G_CALLBACK(StaticButtonPressed), this);
		    gtk_box_pack_start(GTK_BOX(hbox), mLoadButton, true, true, 5);
        }

		gtk_container_add(GTK_CONTAINER(parent), hbox);
	}
}

void Chooser::RowSelected(GtkListBox* self, GtkListBoxRow* row, gpointer userData)
{
    if (mInCallback == false)
    {
        mInCallback = true;
        if (gChooserDebug) printf("chooser: enter callback\n");

        int index = gtk_list_box_row_get_index(row);
        if (gChooserDebug) printf("chooser: selected %d\n", index);

        const Row& row = mRows[index];
        if (row.mIsDir)
        {
            const char* name = row.mName.c_str();
            if (ChangeDirectory(name))
                PopulateListbox();
            else
                printf("%s: failed to chdir\n", name);
        }
        
        if (gChooserDebug) printf("chooser: leave callback\n");
        mInCallback = false;
    }
}

void Chooser::ButtonPressed(GtkWidget* widget)
{
    if (mInCallback == false)
    {
        mInCallback = true;

        if (widget == mHomeButton)
        {
            if (ChangeDirectory(mHomePath.c_str()))
                PopulateListbox();

        }
        else if (widget == mUpButton)
        {
            std::string focus;
            if (const char* tail = strrchr(mCurrPath.c_str(), '/'))
                focus = (tail + 1);

            if (ChangeDirectory(".."))
                PopulateListbox(focus.length() ? focus.c_str() : nullptr);
        }
        else if (widget == mLoadButton)
        {
            mMPD.PlayDirectory(mCurrPath.c_str());
        }
        else
            assert(false);

        mInCallback = false;
    }
}

void Chooser::PopulateListbox(const char* focus)
{
    struct Dummy
    {
        static void Foo(GtkWidget* widget, gpointer data)
        {
            printf("- %p\n", widget);
        }
    };

    // remove old listbox
    // listbox generates gtk errors if you remove all its contents from a callback
    // - you can do some cool things with model, 
    //   https://github.com/ToshioCP/Gtk4-tutorial/blob/main/gfm/sec29.md
    //   but it requires exposing the symbol table for the reflection to work
    // - i noticed that file chooser just recreates the model in 
    //   update_current_folder_get_info_cb()
    //   so i'm going with a simple design like that
    if (mListbox)
    {
        mRows.clear();

        gtk_container_remove(GTK_CONTAINER(mScroll), mListbox);
        mListbox = nullptr;
    }

    // create listbox
    if (mListbox = gtk_list_box_new())
    {
        g_signal_connect(mListbox, "row-selected", G_CALLBACK(StaticRowSelected), this);
        mListboxDrawSignalHandler = g_signal_connect(mListbox, "draw", G_CALLBACK(StaticDraw), this);

        gtk_container_add(GTK_CONTAINER(mScroll), mListbox);
    }

    gtk_widget_set_visible(mListbox, true);

    // populate listbox
    // https://fossies.org/linux/gtk+/examples/listbox-dnd.c
    if (gChooserDebug)
    {
        printf("chooser: foreach after remove\n");
        gtk_container_foreach(GTK_CONTAINER(mListbox), Dummy::Foo, this);
    }

    if (gChooserDebug) printf("chooser: add\n");
    const char* dirname = mCurrPath.c_str();
    if (DIR* dir = opendir(dirname))
    {
        struct CleanEntry
        {
            static bool comparitor(const CleanEntry& a, const CleanEntry& b)
            {
                if ((int)a.mIsDir < (int)b.mIsDir)
                    return false;

                return strcmp(a.mName.c_str(), b.mName.c_str()) < 0;
            }

            std::string mName;
            bool mIsDir;
        };

        std::vector<CleanEntry> cleanEntries;
        while(dirent* dirent = readdir(dir))
        {
            CleanEntry cleanEntry;
            cleanEntry.mName = dirent->d_name;
            cleanEntry.mIsDir = (dirent->d_type & DT_DIR);
            cleanEntries.push_back(cleanEntry);
        }
        std::sort(cleanEntries.begin(), cleanEntries.end(), CleanEntry::comparitor);

        for(const CleanEntry& entry : cleanEntries)
        {
            if (entry.mName == "." || entry.mName == "..")
                continue;

            bool isRow = false;
            if (focus && entry.mName == focus)
                isRow = true;

            GtkWidget* newRow = AddRow(entry.mName.c_str(), entry.mIsDir);
            if (focus && entry.mName == focus)
                mScrollRow = newRow;
        }

        closedir(dir);
    }
    else
        printf("mpd: opendir(%s) failed\n", dirname);

    if (gChooserDebug) 
    {
        printf("chooser: foreach after add\n");
        gtk_container_foreach(GTK_CONTAINER(mListbox), Dummy::Foo, this);
    }

    //
    gtk_label_set_text(GTK_LABEL(mPathWidget), mCurrPath.c_str());
}

GtkWidget* Chooser::AddRow(const char* label, const bool isDir)
{
    if (GtkWidget* rowWidget = gtk_list_box_row_new())
    {
        GtkWidget* labelWidget;

        // i'm definitely getting non-utf8 back from readdir() under wsl2, eg. trentem<\xf8>ller
        // attempts to convert readdir() results into utf-8, all fail. despite this indicating it's exactly what you need
        // https://web.mit.edu/barnowl/share/gtk-doc/html/glib/glib-Character-Set-Conversion.html
        // also tried direct from the readdir() call, no change
        //
        //gchar* utf8label = g_convert(label, -1, "ISO-8859-1", "UTF-8", nullptr, nullptr, nullptr);
        //gchar* utf8label = g_locale_to_utf8(label, -1, nullptr, nullptr, nullptr);
        GError* error = nullptr;
        gchar* utf8label = g_filename_to_utf8(label, -1, nullptr, nullptr, &error);

        if (labelWidget = gtk_label_new(utf8label ? utf8label : label))
        {
            if (isDir)
                gtk_label_set_attributes(GTK_LABEL(labelWidget), mAttrList);

            gtk_widget_set_halign(labelWidget, GTK_ALIGN_START);

            constexpr bool cropStart = false;
            PangoEllipsizeMode mode = cropStart ? PANGO_ELLIPSIZE_START : PANGO_ELLIPSIZE_END;
            gtk_label_set_ellipsize(GTK_LABEL(labelWidget), mode);
            gtk_widget_set_hexpand(labelWidget, false);

            gtk_container_add(GTK_CONTAINER(rowWidget), labelWidget);
        }

        gtk_list_box_insert(GTK_LIST_BOX(mListbox), rowWidget, -1);

        Row row;
        row.mName = label;
        row.mIsDir = isDir;
        row.mRow = rowWidget;
        row.mLabel = labelWidget;
        mRows.push_back(row);

        gtk_widget_set_visible(labelWidget, true);
        gtk_widget_set_visible(rowWidget, true);

        if (gChooserDebug) printf("- added row %p\n", row);

        if (utf8label)
            g_free(utf8label);

        return rowWidget;
    }

    return nullptr;
}

bool Chooser::Draw(GtkWidget* widget, cairo_t* cr)
{
    if (ScrollListbox())
    {
        g_signal_handler_disconnect(mListbox, mListboxDrawSignalHandler);
        mListboxDrawSignalHandler = 0;
    }

    return false;
}

bool Chooser::ScrollListbox()
{
    if (mScrollRow)
    {
        // https://stackoverflow.com/questions/62453446/scroll-to-selected-row-in-gtklistbox
        // approach basically works, but my listbox is wrapped in a scroll, so we need to use the scroll instead of the listbox
        // various other approaches use g_idle_add(), i've hooked the draw signal, i suspect we no longer need the 'if'
        gint x, y;
        if (gtk_widget_translate_coordinates(mScrollRow, mScroll, 0, 0, &x, &y) && y >= 0)
        {
            #if 0
            // in the sample code this is used to scroll 'up a bit', ie. subtract prefh*2
            // maybe we want the item to be in the centre of the screen?
            gint minw, prefh;
            gtk_widget_get_preferred_height(mScrollRow, &minw, &prefh);
            printf("%d,%d\n", minw, prefh);
            #endif

            GtkAdjustment* adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(mScroll));
            gtk_adjustment_set_value(adjustment, y);

            mScrollRow = nullptr;
        }
        else
        {
            return false;
        }
    }

    return true;
}

bool Chooser::ChangeDirectory(const char* relativePath)
{
    bool ok = false;

    char oldDir[512];
    getcwd(oldDir, sizeof(oldDir));

    std::string tryDir;
    if (*relativePath == '/')
        tryDir = relativePath;
    else
        tryDir = mCurrPath + "/" + relativePath;

    if (chdir(tryDir.c_str()) == 0)
    {
        // get the updated path after the chdir()
        char newDir[512];
        getcwd(newDir, sizeof(newDir));

        mCurrPath = newDir;

        // restore old directory
        chdir(oldDir);

        ok = true;
    }

    return ok;
}
