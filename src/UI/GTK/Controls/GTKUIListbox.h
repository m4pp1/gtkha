#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUIListbox : public GtkUIControl
{
public:
	static constexpr bool gChooserDebug = false;

	GtkUIListbox(const GtkUIFactoryState& globals, const UIListbox& uiState)
		: GtkUIControl(globals, uiState)
	{
		mScroll = gtk_scrolled_window_new(nullptr, nullptr);
		mScrollTo.SetScroll(mScroll);

		// TODO: filthy hardcode
		if (GtkWidget* bar = gtk_scrolled_window_get_vscrollbar(GTK_SCROLLED_WINDOW(mScroll)))
		{
			// https://stackoverflow.com/questions/52414202/gtkscrolledwindow-how-to-always-show-the-overlay-scrollbar
			// force vertical scrollbar visible
			gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(mScroll), GTK_POLICY_NEVER, GTK_POLICY_ALWAYS);
			// prevent auto-hide of scrollbars
			g_object_set(mScroll, "overlay-scrolling", FALSE , NULL);

			// set scrollbar width (ie. the entire bar area of the listbox)
			gtk_widget_set_size_request(bar, 50, -1);

			// set the size of the slider within that scrollbar
			// we also set the buttons to be small, none of the following worked: neither visible, visibility, display
			const char* css = 
				"slider { min-width: 40px; min-height: 80px; } "\
				"button.up { min-height: 0px; } "\
				"button.down { min-height: 0px; } ";			
			mProvider = gtk_css_provider_new();
			if (gboolean ok = gtk_css_provider_load_from_data(mProvider, css, strlen(css), nullptr))
				if (GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(bar)))
					gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(mProvider), GTK_STYLE_PROVIDER_PRIORITY_USER);
		}

		PopulateListbox(uiState);

		mWidget = mScroll;
	}

	~GtkUIListbox()
	{
		g_object_unref(mProvider);	
	}

	virtual void ConnectSignals(void* callbackData) override
	{
		// we can't connect row-selected here, **as mListbox is recreated every time the contents changes**
		// so we'll just save off the pointer
		mCallbackData = callbackData;

		/* mScroll is not recreated, so we can hook it here
		GtkAdjustment* vadj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(mScroll));
	    g_signal_connect(vadj, "value-changed", G_CALLBACK(Static_OnVAdjustmentValueChanged), this);*/
	}

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UIListbox& list = UICast::ToListbox(control);

		GtkUIControl::CopyNativeToUIControl(control);

		GtkListBoxRow* row = gtk_list_box_get_selected_row(GTK_LIST_BOX(mListbox));
		int selected = -1;
		for(int i = 0; i < mRows.size(); ++i)
			if (mRows[i].mRow == GTK_WIDGET(row))
				selected = i;
		list.mSelected = selected;
	}

	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UIListbox& list = UICast::ToListbox(control);

		GtkUIControl::CopyUIControlToNative(control);

		if (list.mDirty)
		{
			list.mDirty = false;

			PopulateListbox(list);
		}
	}

private:
	void* mCallbackData = nullptr;
	static void Static_RowSelected(GtkListBox* widget, GtkListBoxRow* row, gpointer userData)
	{
		// ideally: ((Chooser*)userData)->RowSelected(self, row, userData);
		// however, my message mechanic doesn't support getting any other data through, so we'll just have to get it again in Read()
		Static_SendMessage(GTK_WIDGET(widget), userData);
	}

	GtkWidget* mScroll = nullptr;
	GtkWidget* mListbox = nullptr;
	GtkCssProvider* mProvider = nullptr;

	// native row representation
	struct Row
	{
		std::string mName;

		GtkWidget* mRow;
		GtkWidget* mLabel;
	};
	std::vector<Row> mRows;

	void PopulateListbox(const UIListbox& uiState)
	{
		struct Helper
		{
			static void Log(GtkWidget* widget, gpointer data)
			{
				printf("- %p\n", widget);
			}
		};

		int scrollIndex = uiState.mScrollIndex;
		if (uiState.mAttemptPreserveScrollPositionOnDirty && mListbox && mRows.size() && scrollIndex == -1)
		{
			// clunky attempt to preserve scroll position (to index resolution)
			// - possibly we can instead preserve the adj value, but we still need to defer-set this
			// - google implies if we hook size-allocate we can avoid the frame of flicker
			GtkAdjustment* vadj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(mScroll));
			gint y = (gint)gtk_adjustment_get_value(vadj);
			GtkListBoxRow* row = gtk_list_box_get_row_at_y(GTK_LIST_BOX(mListbox), y + 1);
			if (row)
			{
				int index = gtk_list_box_row_get_index(row);
				//printf("scroll: %d\n", index);
				scrollIndex = index;
			}
		}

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
			g_signal_connect(mListbox, "row-selected", G_CALLBACK(Static_RowSelected), mCallbackData);

			// draw will only go here, so just use a local pointer
			mScrollTo.SetupHandler(mListbox);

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

		GtkWidget* scrollRow = nullptr;
		int index = 0;
		for(const UIListbox::Row& rowIn : uiState.mRows)
		{
			GtkWidget* newRow = AddRow(rowIn.mText.c_str(), rowIn.mFlags);
			if (index == scrollIndex)
				scrollRow = newRow;

			index++;
		}
		mScrollTo.SetScrollRow(scrollRow);

		if (gChooserDebug) 
		{
			printf("chooser: foreach after add\n");
			gtk_container_foreach(GTK_CONTAINER(mListbox), Helper::Log, this);
		}
	}

	GtkWidget* AddRow(const char* label, const int flags)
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
				int gtkFlags = 0;
				if (flags & UIListbox::Row::Flag_Large)
					gtkFlags |= Pango::Flag_Large;
				if (flags & UIListbox::Row::Flag_Italic)
					gtkFlags |= Pango::Flag_Italic;

				if (flags)
					gtk_label_set_attributes(GTK_LABEL(labelWidget), mPango[gtkFlags].mAttrList);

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

	// pango: https://stackoverflow.com/questions/66448916/how-do-i-change-the-text-size-of-a-gtklabel-using-gtk-label-set-attributes
	struct Pango
	{
		static constexpr int Flag_Large  = 0x01;
		static constexpr int Flag_Italic = 0x02;

		Pango(int flags)
		{
			mAttrList = pango_attr_list_new();
			mFontDesc = pango_font_description_new();

			if (flags & Flag_Large)
				pango_font_description_set_size(mFontDesc, 24 * PANGO_SCALE); // eg. 36
			if (flags & Flag_Italic)
				pango_font_description_set_style(mFontDesc, PANGO_STYLE_ITALIC);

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
	} mPango[4] = { 0, 1, 2, 3 };

	class ScrollTo
	{
	public:
		void SetScroll(GtkWidget* scroll) { mScroll = scroll; }

		void SetupHandler(GtkWidget* listbox)
		{
			mListbox = listbox;
			mListboxDrawSignalHandler = g_signal_connect(mListbox, "draw", G_CALLBACK(StaticDraw), this);
		}

		void SetScrollRow(GtkWidget* scrollRow) { mScrollRow = scrollRow; }

	private:
		static bool StaticDraw(GtkWidget* widget, cairo_t* cr, gpointer userData)
		{
			ScrollTo* owner = (ScrollTo*)userData;
			return owner->Draw(widget, cr);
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

		GtkWidget* mScroll;
		GtkWidget* mListbox;
		GtkWidget* mScrollRow = nullptr;
		gulong mListboxDrawSignalHandler = 0;
	} mScrollTo;
};
