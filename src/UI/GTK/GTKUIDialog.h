#pragma once
#include "common.h"
#include "UI/UIDialog.h"
#include <gtk/gtk.h>
#include <mutex>

class UIMain;

class GTKUIDialog : public UIDialog
{
public:
	GTKUIDialog(const Setup& setup, GtkWindow* mainWindow, UIMain* owner);
	~GTKUIDialog();

	static void Static_Tick();

protected:
	virtual void SetLabel(const char* label) override;
	virtual void Closed() override;

private:
	// queueing to main thread cruft 
	struct Event
	{
		Event(GTKUIDialog* dialog)
			: mDialog(dialog)
		{
		}
		virtual ~Event() = default;

		virtual void Process() = 0;

		GTKUIDialog* mDialog;
	};

	void QueueEvent(Event* event);

	struct CtorEvent : Event
	{
		CtorEvent(GTKUIDialog* dialog, const Setup& setup, GtkWindow* mainWindow)
			: Event(dialog)
			, mSetup(setup)
			, mMainWindow(mainWindow)
		{
		}

		virtual void Process() override
		{
			mDialog->Event_Ctor(mSetup, mMainWindow);
		}

		GTKUIDialog::Setup mSetup;
		GtkWindow* mMainWindow;
	};

	struct SetEvent : Event
	{
		SetEvent(GTKUIDialog* dialog, const char* text)
			: Event(dialog)
			, mText(text)
		{
		}

		virtual void Process() override
		{
			mDialog->Event_Set(mText);
		}

		std::string  mText;
	};

	struct DtorEvent : Event
	{
		DtorEvent(GTKUIDialog* dialog)
			: Event(dialog)
		{
		}

		virtual void Process() override
		{
			mDialog->Event_Dtor();
		}
	};

	void Event_Ctor(const Setup& setup, GtkWindow* mainWindow);
	void Event_Set(const std::string& text);
	void Event_Dtor();

	static std::mutex          gEventsMutex;
	static std::vector<Event*> gEvents;

private:
	static void Static_Response(GtkDialog* dialog, gint response_id, gpointer user_data)
	{
		GTKUIDialog* pThis = (GTKUIDialog*)user_data;
		pThis->Response(response_id);
	}
	void Response(gint response_id);

	UIMain* mOwner;
	Callback* mCallback;

	GtkWidget* mDialog = nullptr;
	GtkWidget* mLabel;
};
