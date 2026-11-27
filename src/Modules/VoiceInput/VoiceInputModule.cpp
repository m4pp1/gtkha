#include "Modules/VoiceInput/VoiceInputModule.h"
#include <gtk/gtk.h> // bad: we should use the ui abstraction

REGISTER_MODULE_FACTORY(VoiceInput, VoiceInputModule, VoiceInputModule);

VoiceInputModule* VoiceInputModule::mThis;

VoiceInputModule::VoiceInputModule(const InitParams& initParams)
	: Module(initParams)
{
	mThis = this;

	// not super suitable as a bang, as the result text won't come back immediately
	// but it's a convenient trigger mechanism for now
	Exec::RegisterBang("voice_request", Static_Bang_Request);
}

VoiceInputModule::~VoiceInputModule()
{
	mThis = nullptr;
}

static void DummyCallback(bool success, const char* text)
{
	printf("success:%d text: %s\n", success, text);
}

int VoiceInputModule::Bang_Request(const char* args, Exec::TStringArray* outStrings)
{
	Request(&DummyCallback);
	return 0;
}

void VoiceInputModule::Request(VoiceCallback callback)
{
	assert(!mCallback);
	mCallback = callback;

	extern GtkWindow* GetMainWindow(); // bad
	GtkWindow* parent = GetMainWindow();

	// https://docs.gtk.org/gtk3/class.Dialog.html
	GtkWidget* dialog = gtk_dialog_new_with_buttons(
		"Title", 
		parent, 
		GTK_DIALOG_DESTROY_WITH_PARENT,
		("_CANCEL"), // first_button_text
		GTK_RESPONSE_NONE,
		NULL);

	GtkWidget* content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));

	GtkWidget* label = gtk_label_new("Text");
	gtk_widget_set_size_request(label, 160, 100);

	g_signal_connect_swapped(dialog, "response", G_CALLBACK(Static_Response), dialog);

	gtk_container_add(GTK_CONTAINER(content_area), label);
	gtk_widget_show_all(dialog);

	// prevent interaction without anything else
	gtk_window_set_modal(GTK_WINDOW(dialog), true);

	// TODO: run something in background, eg. popen()
	// we can maybe then check on its progress in tick
	// and close the dialog when it completes
}

void VoiceInputModule::Response(GtkWidget* widget)
{
	gtk_widget_destroy(widget);
	assert(mCallback);
	(*mCallback)(false, "hello");
	mCallback = nullptr;
}
