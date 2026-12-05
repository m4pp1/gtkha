#pragma once
#include "common.h"

typedef struct _GtkWindow GtkWindow;

// - dialogs are modal
// - UIDialog* should be considered a handle, you interact with it via UIMain
// - work area will only contain a label and buttons.
//   maybe we consider adding other content later, but that gets involved
class UIDialog
{
public:
	static constexpr int Button_Ok     = 1;
	static constexpr int Button_Cancel = 2;

	class Callback
	{
	public:
		// callback being fired implies the dialog is closed and deleted, null your pointer
		virtual void DialogCallback(int button) = 0;
	};

	struct Setup
	{
		const char* mTitle = nullptr;    // mandatory
		uint        mButtons = 0;        // mandatory
		Callback*   mCallback = nullptr;

		const char* mLabel = nullptr;
		int         mLabelWidth = 500;   // wide enough for the process output. gtk_label_set_width_chars() exists, but feels more fiddly
		int         mNumLines = -1;
	};

	UIDialog(const Setup& setup, GtkWindow* mainWindow) {}

protected:
	// remaining interface is only intended to be used by classes deriving UIMain
	friend class GtkUIMain; // c++ can only friend to concrete classes, so we need to be explicit. alternative: passkey idiom
	virtual void SetLabel(const char* label) = 0;
	virtual void Closed() = 0;
};
