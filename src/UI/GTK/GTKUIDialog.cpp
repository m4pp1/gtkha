// https://docs.gtk.org/gtk3/class.Dialog.html
#include "UI/GTK/GTKUIDialog.h"
#include "UI/UIMain.h"

GTKUIDialog::GTKUIDialog(const Setup& setup, GtkWindow* mainWindow, UIMain* owner)
	: UIDialog(setup, mainWindow)
	, mOwner(owner)
{
	assert(setup.mCallback);
	mCallback = setup.mCallback;

	GtkWindow* parent = mainWindow;

	assert(setup.mButtons == Button_Cancel);

	assert(setup.mTitle);
	GtkWidget* dialog = gtk_dialog_new_with_buttons(
		setup.mTitle, 
		parent, 
		GTK_DIALOG_DESTROY_WITH_PARENT,
		// vararg buttons: just pass a terminator and we'll add them after
		NULL);

	assert(setup.mButtons);
	if (setup.mButtons & Button_Cancel)
		gtk_dialog_add_button(GTK_DIALOG(dialog), ("_CANCEL"), GTK_RESPONSE_CANCEL);

	GtkWidget* content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));

	GtkWidget* label = gtk_label_new(setup.mLabel ? setup.mLabel : "");
	gtk_widget_set_size_request(label, setup.mLabelWidth, -1);
	if (setup.mNumLines != -1)
	{
		gtk_widget_set_hexpand(label, true);
		gtk_widget_set_vexpand(label, true);

		gtk_widget_set_halign(label, GTK_ALIGN_FILL);
		gtk_widget_set_valign(label, GTK_ALIGN_FILL);

		gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
		gtk_label_set_yalign(GTK_LABEL(label), 0.0f);

		gtk_label_set_lines(GTK_LABEL(label), setup.mNumLines);
	}

	g_signal_connect(dialog, "response", G_CALLBACK(Static_Response), this);

	gtk_box_pack_start(GTK_BOX(content_area), label, true, true, 5);
	gtk_widget_show_all(dialog);

	// prevent interaction with anything else
	gtk_window_set_modal(GTK_WINDOW(dialog), true);

	//
	mDialog = dialog;
	mLabel = label;

	if (setup.mLabel)
		SetLabel(setup.mLabel);
}

GTKUIDialog::~GTKUIDialog()
{
}

void GTKUIDialog::SetLabel(const char* label)
{
	gtk_label_set_text(GTK_LABEL(mLabel), label);
}

void GTKUIDialog::Response(gint response_id)
{
	int button = 0;
	switch(response_id)
	{
	case GTK_RESPONSE_CANCEL:
		button = Button_Cancel;
		break;
	case GTK_RESPONSE_OK:
		button = Button_Ok;
		break;
	}
	assert(button); // TODO: other response->button mappings

	mCallback->DialogCallback(button);
	mOwner->CloseDialog(this);
}

void GTKUIDialog::Closed()
{
	assert(mDialog);
	gtk_widget_destroy(mDialog);
	mDialog = nullptr;
}
