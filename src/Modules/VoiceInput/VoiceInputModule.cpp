#include "Modules/VoiceInput/VoiceInputModule.h"
#include "Util/Config/ConfigFile.h"
#include <gtk/gtk.h> // bad: we should use the ui abstraction
#include <fcntl.h>

REGISTER_MODULE_FACTORY(VoiceInput, VoiceInputModule, VoiceInputModule);

class StaticVoiceInputCallback : public VoiceInputCallback
{
public:
	virtual void VoiceCallback(bool success, const char* text) override
	{
		printf("success:%d text: %s\n", success, text);
	}
} gStaticVoiceInputCallback;

VoiceInputModule* VoiceInputModule::mThis;

VoiceInputModule::VoiceInputModule(const InitParams& initParams)
	: Module(initParams)
{
	mThis = this;

	mDevice = initParams.mModuleConfig.GetMandatoryValue("device");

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

void VoiceInputModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	mUIMain = initMainWindowState.mUIMain;
	mMainWindow = initMainWindowState.mWindow;
}

void VoiceInputModule::DestroyMainWindow()
{
	mUIMain = nullptr;
	mMainWindow = nullptr;
}

int VoiceInputModule::Bang_Request(const char* args, Exec::TStringArray* outStrings)
{
	Request(&gStaticVoiceInputCallback);
	return 0;
}

void VoiceInputModule::Request(VoiceInputCallback* callback)
{
	assert(!mCallback);
	mCallback = callback;

	GtkWindow* parent = mMainWindow;

	// https://docs.gtk.org/gtk3/class.Dialog.html
	GtkWidget* dialog = gtk_dialog_new_with_buttons(
		"Listening...", 
		parent, 
		GTK_DIALOG_DESTROY_WITH_PARENT,
		("_CANCEL"), // first_button_text
		GTK_RESPONSE_NONE,
		NULL);

	GtkWidget* content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));

	GtkWidget* label = gtk_label_new("");
	gtk_widget_set_size_request(label, 500, -1);  // wide enough for the process output. gtk_label_set_width_chars() exists, but feels more fiddly
	gtk_label_set_lines(GTK_LABEL(label), MaxLines);

	g_signal_connect_swapped(dialog, "response", G_CALLBACK(Static_Response), dialog);

	gtk_container_add(GTK_CONTAINER(content_area), label);
	gtk_widget_show_all(dialog);

	// prevent interaction without anything else
	gtk_window_set_modal(GTK_WINDOW(dialog), true);

	//
	mDialog = dialog;
	mLabel = label;

	// build command
	std::string cmd = "./scripts/speech_to_text.sh";
	cmd.append(" ");
	cmd.append(mDevice);
	
	// popen: https://stackoverflow.com/a/1736861
	mPipe = popen(cmd.c_str(), "r");
	if (mPipe != nullptr)
	{
		mFileNo = fileno(mPipe);
		fcntl(mFileNo, F_SETFL, O_NONBLOCK);	
	}
	ResetLines();
	UpdateLabel();
}

void VoiceInputModule::Main_Tick()
{
	if (mPipe)
	{
		char buf[LineBufferChars + 1];

		ssize_t r = read(mFileNo, buf, LineBufferChars);
		if (r == -1 && errno == EAGAIN)
		{
			// no data
			//printf("voice: no data\n");
		}
		else if (r > 0)
		{
			// data
			buf[r] = 0;

			printf("voice: {%s}\n", buf);
			AddText(buf);
			UpdateLabel();
		}
		else
		{
			// pipe closed
			printf("voice: closed\n");
			CallbackAndCleanUp(true);
		}
	}
}

void VoiceInputModule::AddText(const char* buffer)
{
	Line& lastLine = mLines[MaxLines - 1];
	for(const char* c = buffer; *c; c++)
	{
		switch(*c)
		{
		case '\n':
			ScrollUp();
			break;
		case '\r':
			lastLine.mWrite = 0;
			break;
		default:
			if (lastLine.mWrite == LineBufferChars)
				ScrollUp();
			lastLine.mBuf[lastLine.mWrite++] = *c;
			break;			
		}
	}
}

void VoiceInputModule::ScrollUp()
{
	Line& lastLine = mLines[MaxLines - 1];
	mResult = lastLine;

	for(int inLine = 1; inLine < MaxLines; ++inLine)
		mLines[inLine - 1] = mLines[inLine];
	lastLine.Reset();
}

void VoiceInputModule::UpdateLabel()
{
	std::string buf; // dynamic allocation to avoid fixed buffer size: kiss
	for(const Line& line : mLines)
	{
		buf.append(line.mBuf);
		buf.append("\r\n");
	}
	gtk_label_set_text(GTK_LABEL(mLabel), buf.c_str());
}

void VoiceInputModule::Response()
{
	// called by cancel: note that pclose() doesn't actually kill the task (but will prevent output)
	// see https://stackoverflow.com/questions/548063/kill-a-process-started-with-popen
	CallbackAndCleanUp(false);
}

void VoiceInputModule::CallbackAndCleanUp(bool success)
{
	int ret = WEXITSTATUS(pclose(mPipe));
	printf("voice: pclose() return code %d\n", ret);
	mPipe = nullptr;

	// 0: ok, else: error code
	if (ret)
		success = false;

	// vaguely script specific workaround for "parsing didn't fail, but we also didn't produce any output"
	const char* result = mResult.mBuf;
	if (success && !strlen(result))
	{
		success = false;
		result = "";
	}

	gtk_widget_destroy(mDialog);
	mDialog = nullptr;

	assert(mCallback);
	mCallback->VoiceCallback(success, result);
	mCallback = nullptr;
}