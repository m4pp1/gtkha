#pragma once
#include "common.h"
#include "UI/UIDialog.h"
#include <gtk/gtk.h>

class UIMain;

class GTKUIDialog : public UIDialog
{
public:
	GTKUIDialog(const Setup& setup, GtkWindow* mainWindow, UIMain* owner);
	~GTKUIDialog();

protected:
	virtual void SetLabel(const char* label) override;
	virtual void Closed() override;

private:
	static void Static_Response(GtkDialog* dialog, gint response_id, gpointer user_data)
	{
		GTKUIDialog* pThis = (GTKUIDialog*)user_data;
		pThis->Response(response_id);
	}
	void Response(gint response_id);

	UIMain* mOwner;
	Callback* mCallback;

	GtkWidget* mDialog;
	GtkWidget* mLabel;
};
