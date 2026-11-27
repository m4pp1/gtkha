#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/Exec.h"

typedef void (*VoiceCallback)(bool success, const char* text);

class VoiceInputModule : public Module
{
public:
	VoiceInputModule(const InitParams& initParams);
	virtual ~VoiceInputModule();

	void Request(VoiceCallback callback);

private:
	static VoiceInputModule* mThis;
	VoiceCallback mCallback = nullptr;

	static int Static_Bang_Request(const char* args, Exec::TStringArray* outStrings) { return mThis->Bang_Request(args, outStrings); }
	int Bang_Request(const char* args, Exec::TStringArray* outStrings);

	static void Static_Response(GtkWidget* widget) { mThis->Response(widget); }
	void Response(GtkWidget* widget);
};
