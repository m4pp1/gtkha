#pragma once
#include "UI/GTK/GTKUIControl.h"

#define GTK3_FIX_COMBO // useful to turn this off for debugging sometimes

class GtkUISelect : public GtkUIControl
{
public:
	GtkUISelect(const GtkUIFactoryState& globals, const UISelect& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* select = gtk_combo_box_text_new();

		// thanks: https://stackoverflow.com/questions/43414163/gtk-mm-limit-width-of-combobox
		if (GtkCellLayout* layout = GTK_CELL_LAYOUT(select))
		{
			GList* head = gtk_cell_layout_get_cells(layout);
			for(GList* item = head; item; item = item->next)
			{
				GtkCellRenderer* renderer = GTK_CELL_RENDERER(item->data);
				gtk_cell_renderer_set_fixed_size(renderer, uiState.mSizeX.mValue, -1);
			}
			g_list_free(head);
		}

		mWidget = select;
	}

	virtual void ConnectSignals(void* callbackData) override
	{
		g_signal_connect(mWidget, "changed", G_CALLBACK(Static_DeviceChanged), callbackData);
	}

	#ifdef GTK3_FIX_COMBO
	virtual void PostAttach() override
	{
		// gtk3 combobox doesn't work well on touchscreens, apparently any slight movement breaks it.
		// - gtk patches have been proposed (clunky), but this seems a tolerable workaround:
		//   https://mail.gnome.org/archives/gtk-app-devel-list/2017-June/msg00056.html
		// - the *mouse* behaviour isn't as nice (we can't hold the button down and drag select), 
		//   but having touchscreen is more important to me
		// - a very clunky port from the python provided follows

		GtkWidget* parent = gtk_widget_get_parent(mWidget);

		// get attachment point (somewhat clumsily, using gvalue)
		int left, top;
		{
			GValue leftv = G_VALUE_INIT;
			GValue topv = G_VALUE_INIT;
			g_value_init(&leftv, G_TYPE_INT);
			g_value_init(&topv, G_TYPE_INT);
			gtk_container_child_get_property(GTK_CONTAINER(parent), mWidget, "left-attach", &leftv);
			gtk_container_child_get_property(GTK_CONTAINER(parent), mWidget, "top-attach",  &topv);
			left = g_value_get_int(&leftv);
			top  = g_value_get_int(&topv);
			g_value_unset(&leftv);
			g_value_unset(&topv);
		}

		// create button and hook its clicked callback
		GtkWidget* button = gtk_button_new();
		gtk_button_set_label(GTK_BUTTON(button), "");
		gtk_widget_set_opacity(button, 0);
		g_signal_connect(button, "clicked", G_CALLBACK(Static_Clicked), this);

		// take a reference, so that gtk_container_remove() doesn't delete the object
		// possibly we should hold a reference to our widgets anyway
		{
			g_object_ref(mWidget);

			// remove combobox & reattach with button first
			gtk_container_remove(GTK_CONTAINER(parent), mWidget);

			// TODO: 
			// - shouldn't assume parent is a grid
			//   (possibly python abstraction is more tolerant, or maybe it only works because python isn't statically typed)
			// - possible solution would be to wrap both controls inside another grid container, 
			//   as i don't imagine a box container supports overlapping controls
			gtk_grid_attach(GTK_GRID(parent), button,  left, top, 1, 1);
			gtk_grid_attach(GTK_GRID(parent), mWidget, left, top, 1, 1);

			g_object_unref(mWidget);
		}
	}
	#endif

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UISelect& select = UICast::ToSelect(control);

		GtkUIControl::CopyNativeToUIControl(control);

		select.mSelected = gtk_combo_box_get_active(GTK_COMBO_BOX(mWidget));
	}
	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UISelect& select = UICast::ToSelect(control);

		GtkUIControl::CopyUIControlToNative(control);

		gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(mWidget));
		for(const UISelect::Pair& pair : select.mOptions)
		{
			gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(mWidget), pair.mID.c_str(), pair.mText.c_str());
		}

		gtk_combo_box_set_active(GTK_COMBO_BOX(mWidget), select.mSelected);
	}

private:
	static void Static_DeviceChanged(GtkWidget *widget, gpointer data)
	{
		Static_SendMessage(widget, data);
	}

	static void Static_Clicked(GtkWidget* widget, gpointer data)
	{
		// widget will be a pointer to the button we clicked
		GtkUISelect* pThis = (GtkUISelect*)data;
		gtk_combo_box_popup(GTK_COMBO_BOX(pThis->mWidget));
	}
};
