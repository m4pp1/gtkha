#pragma once
#include "common.h"
#include "UI/UIDialog.h"
#include "Modules/Module.h"
#include "Util/Exec.h"
#include <array>

class VoiceInputCallback
{
public:
	virtual void VoiceCallback(bool success, const char* text) = 0;
};

class VoiceInputModule : public Module, public UIDialog::Callback
{
public:
	VoiceInputModule(const InitParams& initParams);
	virtual ~VoiceInputModule();

	void Request(VoiceInputCallback* callback);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void DestroyMainWindow() override;

	virtual void Main_Tick() override;

private:
	static VoiceInputModule* mThis;
	std::string mDevice;

	UIMain* mUIMain = nullptr;
	GtkWindow* mMainWindow = nullptr;

	VoiceInputCallback* mCallback = nullptr;
	UIDialog* mDialog = nullptr;
	
	FILE* mPipe = nullptr;
	int mFileNo;

	static constexpr size_t MaxLines = 4;
	static constexpr size_t LineBufferChars = 256;
	struct Line
	{
		Line() { Reset(); }
		void Reset()
		{
			memset(mBuf, 0, sizeof(mBuf));
			mWrite = 0;
		};

		char mBuf[LineBufferChars + 1];
		int mWrite;
	};
	std::array<Line, MaxLines> mLines; // flat array with inline buffer: kiss
	Line mResult;
	void ResetLines()
	{
		for(Line& line : mLines)
			line.Reset();
		mResult.Reset();
	}
	void AddText(const char* buffer);
	void ScrollUp();
	void UpdateLabel();

	static int Static_Bang_Request(const char* args, Exec::TStringArray* outStrings) { return mThis->Bang_Request(args, outStrings); }
	int Bang_Request(const char* args, Exec::TStringArray* outStrings);

	virtual void DialogCallback(int button) override;
	void CallbackAndCleanUp(bool success);
};
