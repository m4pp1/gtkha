#include "Modules/VoiceInput/VoiceInputModule.h"
#include <gtk/gtk.h> // bad: we should use the ui abstraction
#include <fcntl.h>

REGISTER_MODULE_FACTORY(VoiceInput, VoiceInputModule, VoiceInputModule);

VoiceInputModule* VoiceInputModule::mThis;

VoiceInputModule::VoiceInputModule(const InitParams& initParams)
	: Module(initParams)
{
	mThis = this;

	// not super suitable as a bang, as the result text won't come back immediately
	// but it's a convenient trigger mechanism for now
	Exec::RegisterBang("voice_request", Static_Bang_Request);

	static constexpr float UpdateFrequency = 0.1f; // SparkFun_UpdateFrequency
	RegisterForTick(initParams.mRefreshHandler, UpdateFrequency);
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
	gtk_widget_set_size_request(label, 500, 100); // wide enough for the process output

	g_signal_connect_swapped(dialog, "response", G_CALLBACK(Static_Response), dialog);

	gtk_container_add(GTK_CONTAINER(content_area), label);
	gtk_widget_show_all(dialog);

	// prevent interaction without anything else
	gtk_window_set_modal(GTK_WINDOW(dialog), true);

	//
	mDialog = dialog;
	mLabel = label;

	// https://stackoverflow.com/a/1736861
	const char* cmd = "~/vosk/bin/test.sh";
	mPipe = popen(cmd, "r");
	if (mPipe != nullptr)
	{
		mFileNo = fileno(mPipe);
		fcntl(mFileNo, F_SETFL, O_NONBLOCK);	
	}
	strcpy(mLineBuf, "");
}

void VoiceInputModule::Main_Tick()
{
	if (mPipe)
	{
		ssize_t r = read(mFileNo, mLineBuf, BufferSize);
		if (r == -1 && errno == EAGAIN)
		{
			// no data
			//printf("voice: no data\n");
		}
		else if (r > 0)
		{
			// data
			mLineBuf[r] = 0;
			printf("voice: {%s}\n", mLineBuf);

			// ideally we'd handle multi-line stuff better
			gtk_label_set_text(GTK_LABEL(mLabel), mLineBuf);
		}
		else
		{
			// pipe closed
			printf("voice: closed\n");
			CallbackAndCleanUp(true);
		}
	}
}

void VoiceInputModule::Response(GtkWidget* widget)
{
	CallbackAndCleanUp(false); //gtk_widget_destroy(widget);
}

void VoiceInputModule::CallbackAndCleanUp(bool success)
{
	int ret = WEXITSTATUS(pclose(mPipe));
	printf("voice: pclose() return code %d\n", ret);
	mPipe = nullptr;

	gtk_widget_destroy(mDialog);
	mDialog = nullptr;

	assert(mCallback);
	(*mCallback)(success, mLineBuf);
	mCallback = nullptr;
}