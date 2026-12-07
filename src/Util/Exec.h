#pragma once
#include "common.h"

class UIMain;
typedef struct _GtkWindow GtkWindow;

namespace Exec
{
	typedef std::vector<std::string> TStringArray;
	typedef int (*Bang)(const char* args, TStringArray* outStrings);

	void Init(UIMain* uiMain, GtkWindow* mainWindow);

	// anyone old enough to remember https://en.wikipedia.org/wiki/LiteStep
	void RegisterBang(const char* name, Bang bang);

	// designed as a drop in replacement for system() calls
	// - with the weird return value quirks that implies
	//   ie. 0 = no error, else = some kind of error
	//   rather than returning 'true' if it passed
	// - mute means redirect to /dev/null
	//   which we don't want to embed into the command :S
	int Run(const char* cmd, bool mute, TStringArray* output = nullptr);
}
