#pragma once
#include "UI/GTK/GTKUIControl.h"

constexpr bool gChooserDebug = false;

class GtkUIListbox : public GtkUIControl
{
public:
	GtkUIListbox(const GtkUIFactoryState& globals, const UIListbox& uiState)
		: GtkUIControl(globals, uiState)
	{
		mScroll = gtk_scrolled_window_new(nullptr, nullptr);

		// TODO: filthy hardcode
		if (GtkWidget* bar = gtk_scrolled_window_get_vscrollbar(GTK_SCROLLED_WINDOW(mScroll)))
			gtk_widget_set_size_request(bar, 50, -1); 

		PopulateListbox(uiState);

		mWidget = mScroll;
	}

	virtual void ConnectSignals(void* callbackData) override
	{
		// we can't connect row-selected here, as mListbox is recreated every time the contents changes
		// so we'll just save off the pointer
		mCallbackData = callbackData;
	}

	virtual void Read(UIControl& control) const override
	{
		UIListbox& list = UIState::ToListbox(control);

		GtkUIControl::Read(control);

		GtkListBoxRow* row = gtk_list_box_get_selected_row(GTK_LIST_BOX(mListbox));
		int selected = -1;
		for(int i = 0; i < mRows.size(); ++i)
			if (mRows[i].mRow == GTK_WIDGET(row))
				selected = i;
		list.mSelected = selected;

		//select.mSelected = gtk_combo_box_get_active(GTK_COMBO_BOX(mWidget));
	}
	virtual void Write(const UIControl& control) override
	{
		const UIListbox& list = UIState::ToListbox(control);

		GtkUIControl::Write(control);

		if (list.mDirty)
		{
			list.mDirty = false;

			PopulateListbox(list);
		}

		/*gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(mWidget));
		for(const UISelect::Pair& pair : select.mOptions)
		{
			gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(mWidget), pair.mID.c_str(), pair.mText.c_str());
		}

		gtk_combo_box_set_active(GTK_COMBO_BOX(mWidget), select.mSelected);*/
	}

private:
	void* mCallbackData = nullptr;
	static void StaticRowSelected(GtkListBox* widget, GtkListBoxRow* row, gpointer userData)
	{
		// ideally: ((Chooser*)userData)->RowSelected(self, row, userData);
		// however, my message mechanic doesn't support getting any other data through, so we'll just have to get it again in Read()
		Static_SendMessage(GTK_WIDGET(widget), userData);
	}

	GtkWidget* mScroll = nullptr;
	GtkWidget* mListbox = nullptr;

	// native row representation
	struct Row
	{
		std::string mName;

		GtkWidget* mRow;
		GtkWidget* mLabel;
	};
	std::vector<Row> mRows;

	// pango: https://stackoverflow.com/questions/66448916/how-do-i-change-the-text-size-of-a-gtklabel-using-gtk-label-set-attributes
	struct Pango
	{
		Pango()
		{
			mAttrList = pango_attr_list_new();
			mFontDesc = pango_font_description_new();
			pango_font_description_set_size(mFontDesc, 24 * PANGO_SCALE); // eg. 36
			PangoAttribute * attr = pango_attr_font_desc_new(mFontDesc);
			pango_attr_list_insert(mAttrList, attr);
		}
		~Pango()
		{
			pango_font_description_free(mFontDesc); mFontDesc = nullptr;

			if (GSList* list = pango_attr_list_get_attributes(mAttrList))
			{
				for(GSList* item = list; item; item = item->next)
				{
					pango_attribute_destroy((PangoAttribute*)item->data);
				}
				g_slist_free(list);
			}
			pango_attr_list_unref(mAttrList); mAttrList = nullptr;
		}

		PangoAttrList* mAttrList;
		PangoFontDescription* mFontDesc;
	} mPango;

	void PopulateListbox(const UIListbox& uiState)
	{
		struct Helper
		{
			static void Log(GtkWidget* widget, gpointer data)
			{
				printf("- %p\n", widget);
			}
		};

		// remove old listbox
		// listbox generates gtk errors if you remove all its contents from a callback
		// - you can do some cool things with model, 
		//	 https://github.com/ToshioCP/Gtk4-tutorial/blob/main/gfm/sec29.md
		//	 but it requires exposing the symbol table for the reflection to work
		// - i noticed that file chooser just recreates the model in 
		//	 update_current_folder_get_info_cb()
		//	 so i'm going with a simple design like that
		if (mListbox)
		{
			mRows.clear();

			gtk_container_remove(GTK_CONTAINER(mScroll), mListbox);
			mListbox = nullptr;
		}

		// create listbox
		if (mListbox = gtk_list_box_new())
		{
			// row-selected will go to gtkha messaging, so userdata should be gtkhas
			g_signal_connect(mListbox, "row-selected", G_CALLBACK(StaticRowSelected), mCallbackData);

			// draw will only go here, so just use a this pointer
			mListboxDrawSignalHandler = g_signal_connect(mListbox, "draw", G_CALLBACK(StaticDraw), this);

			gtk_container_add(GTK_CONTAINER(mScroll), mListbox);
		}

		gtk_widget_set_visible(mListbox, true);

		// populate listbox
		// https://fossies.org/linux/gtk+/examples/listbox-dnd.c
		if (gChooserDebug)
		{
			printf("chooser: foreach after remove\n");
			gtk_container_foreach(GTK_CONTAINER(mListbox), Helper::Log, this);
		}

		if (gChooserDebug) printf("chooser: add\n");
		#if 1
		mScrollRow = nullptr;
		int index = 0;
		for(const UIListbox::Row& rowIn : uiState.mRows)
		{
			GtkWidget* newRow = AddRow(rowIn.mText.c_str(), rowIn.mLarge);
			if (index == uiState.mScrollIndex)
				mScrollRow = newRow;

			index++;
		}
		#else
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
		#endif

		if (gChooserDebug) 
		{
			printf("chooser: foreach after add\n");
			gtk_container_foreach(GTK_CONTAINER(mListbox), Helper::Log, this);
		}

		//
		/*gtk_label_set_text(GTK_LABEL(mPathWidget), mCurrPath.c_str());*/
	
	}

	GtkWidget* AddRow(const char* label, const bool isDir)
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
					gtk_label_set_attributes(GTK_LABEL(labelWidget), mPango.mAttrList);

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
			//row.mIsDir = isDir;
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

	/*static void Static_DeviceChanged(GtkWidget *widget, gpointer data)
	{
		Static_SendMessage(widget, data);
	}

	static void Static_Clicked(GtkWidget* widget, gpointer data)
	{
		// widget will be a pointer to the button we clicked
		GtkUISelect* pThis = (GtkUISelect*)data;
		gtk_combo_box_popup(GTK_COMBO_BOX(pThis->mWidget));
	}*/

	// scrollto
	GtkWidget* mScrollRow = nullptr;
	gulong mListboxDrawSignalHandler = 0;

	static bool StaticDraw(GtkWidget* widget, cairo_t* cr, gpointer userData)
	{
		return ((GtkUIListbox*)userData)->Draw(widget, cr);
	}

	bool Draw(GtkWidget* widget, cairo_t* cr)
	{
		if (ScrollListbox())
		{
			g_signal_handler_disconnect(mListbox, mListboxDrawSignalHandler);
			mListboxDrawSignalHandler = 0;
		}

		return false;
	}

	bool ScrollListbox()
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
};
