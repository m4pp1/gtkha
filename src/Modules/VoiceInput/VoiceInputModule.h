#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/Exec.h"

typedef void (*VoiceCallback)(bool success, const char* text);

typedef struct _GtkWidget GtkWidget; // from GtkUIFactory.h

class VoiceInputModule : public Module
{
public:
	VoiceInputModule(const InitParams& initParams);
	virtual ~VoiceInputModule();

	void Request(VoiceCallback callback);

	virtual void Main_Tick() override;

private:
	static VoiceInputModule* mThis;
	VoiceCallback mCallback = nullptr;
	GtkWidget* mDialog;
	GtkWidget* mLabel;
	
	FILE* mPipe = nullptr;
	int mFileNo;

	static constexpr size_t BufferSize = 256;
	char mLineBuf[BufferSize + 1];

	static int Static_Bang_Request(const char* args, Exec::TStringArray* outStrings) { return mThis->Bang_Request(args, outStrings); }
	int Bang_Request(const char* args, Exec::TStringArray* outStrings);

	static void Static_Response(GtkWidget* widget) { mThis->Response(widget); }
	void Response(GtkWidget* widget);

	void CallbackAndCleanUp(bool success);
};
