#include "Modules/VoiceInput/VoiceInputModule.h"
#include "UI/UIMain.h"
#include "Util/Config/ConfigFile.h"
#include <fcntl.h>
#include <unistd.h>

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

	assert(mUIMain);
	assert(mMainWindow);

	UIDialog::Setup setup;
	setup.mTitle = "Listening...";
	setup.mButtons = UIDialog::Button_Cancel;
	setup.mCallback = this;
	setup.mNumLines = HistoryBuffer::MaxLines;

	mDialog = mUIMain->CreateModalDialog(setup, mMainWindow);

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
	mHistory.Reset();
	UpdateLabel();
}

void VoiceInputModule::Main_Tick()
{
	if (mPipe)
	{
		char buf[HistoryBuffer::LineBufferChars + 1];

		ssize_t r = read(mFileNo, buf, HistoryBuffer::LineBufferChars);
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
			mHistory.Add(buf);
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

void VoiceInputModule::UpdateLabel()
{
	std::string buf = mHistory.GetAll();

	assert(mUIMain);
	assert(mDialog);
	mUIMain->SetDialogLabel(mDialog, buf.c_str());
}

void VoiceInputModule::DialogCallback(int button)
{
	// caller will have deleted mDialog, clear our pointer
	mDialog = nullptr;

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
	std::string result = mHistory.GetLastLine();
	if (success && !result.length())
	{
		success = false;
		result = "";
	}

	// a non-null pointer implies we are requesting close
	if (mDialog)
	{
		mUIMain->CloseDialog(mDialog);
		mDialog = nullptr;
	}

	assert(mCallback);
	mCallback->VoiceCallback(success, result.c_str());
	mCallback = nullptr;
}
