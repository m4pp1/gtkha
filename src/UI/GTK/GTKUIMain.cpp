#include "UI/GTK/GTKUIMain.h"
#include "UI/GTK/GTKUIFactory.h"
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIDialog.h"
#include "UI/GTK/Controls/Container/GTKUIGridContainer.h"
#include "UI/GTK/Controls/Container/GTKUIBoxContainer.h"
#include "UI/GTK/Controls/Container/GTKUIStackContainer.h"
#include "UI/GTK/Controls/Container/GTKUIFrameContainer.h"
#include "UI/GTK/Controls/Container/GTKUIScrollableContainer.h"
#include "UI/GTK/Controls/GTKUIImage.h"
#include <gdk/gdkkeysyms.h> // for GDK_KEY_*
#include <gdk/gdkx.h>
#include <gdk/gdkwayland.h>

class GtkUIMain : public UIMain
{
public:
	GtkUIMain()
		: UIMain()
	{
		mFactory = CreateGtkUIFactory();
	}

	~GtkUIMain()
	{
		delete mFactory;
	}

	// backend already decided by this point, per https://docs.gtk.org/gdk3/class.DisplayManager.html
	// backend can be forced via env, eg. GDK_BACKEND=x11 ./run.sh
	virtual void DebugLogBackend()
	{
		GdkDisplay* gdkDisplay = gdk_display_get_default();

		const char* name = "unknown";
		if (GDK_IS_X11_DISPLAY(gdkDisplay))
			name = "x11";
		else if (GDK_IS_WAYLAND_DISPLAY(gdkDisplay))
			name = "wayland";

		printf("GDK backend: %s\n", name);
	}

	virtual void SetMainWindow(GtkWindow* mainWindow) override
	{
		mMainWindow = mainWindow;
	}

	virtual bool ControlNeedsContainerAdd(UIControl* control) const override
	{
		const GtkUIControl* nativeControl = (const GtkUIControl*)control->mImpl;
		return nativeControl->GetNeedsAdd();
	}

	virtual void CopyNativeToUIControl(TControlArray& Controls) override
	{
		for(size_t id = 0; id < Controls.size(); ++id)
		{
			UIControl* control = Controls[id];
			const GtkUIControl* nativeControl = (const GtkUIControl*)control->mImpl;

			nativeControl->CopyNativeToUIControl(*control);
		}
	}

	virtual void CopyUIControlToNative(const TControlArray& Controls) override
	{
		// gtk setter methods also generate callbacks, making them indistinguishable from actual user interactions.
		// while we are copying state, disable callbacks
		GtkUIControl::gCallbackEnabled = false;

		for(size_t id = 0; id < Controls.size(); ++id)
		{
			const UIControl* control = Controls[id];
			GtkUIControl* nativeControl = (GtkUIControl*)control->mImpl;

			nativeControl->CopyUIControlToNative(*control);
		}

		GtkUIControl::gCallbackEnabled = true;
	}

	virtual void ApplyLayout(TControlArray& Controls) override
	{
		for(int i = 0; i < Controls.size(); ++i)
		{
			GtkUIControl* native = (GtkUIControl*)Controls[i]->mImpl;
			native->ApplyLayout(*Controls[i]);
		}
	}

	virtual void ContainerApply(UIBoxContainer& container, const UIBoxContainer::Setup& setup) override
	{
		GtkUIBoxContainer* native = (GtkUIBoxContainer*)container.mImpl;
		native->ContainerApply(container, setup);
	}

	virtual void ContainerApply(UIGridContainer& container, const UIGridContainer::Setup& setup) override
	{
		GtkUIGridContainer* native = (GtkUIGridContainer*)container.mImpl;
		native->ContainerApply(container, setup);
	}

	virtual void ContainerApply(UIStackContainer& container, const UIStackContainer::Setup& setup) override
	{
		GtkUIStackContainer* native = (GtkUIStackContainer*)container.mImpl;
		native->ContainerApply(container, setup);
	}

	virtual void ContainerApply(UIFrameContainer& container, const UIFrameContainer::Setup& setup) override
	{
		GtkUIFrameContainer* native = (GtkUIFrameContainer*)container.mImpl;
		native->ContainerApply(container, setup);
	}

	virtual void ContainerApply(UIScrollableContainer& container, const UIScrollableContainer::Setup& setup) override
	{
		GtkUIScrollableContainer* native = (GtkUIScrollableContainer*)container.mImpl;
		native->ContainerApply(container, setup);
	}

	virtual void PostAttach(TControlArray& Controls) override
	{
		for(UIControl* control : Controls)
		{
			GtkUIControl* native = (GtkUIControl*)control->mImpl;

			native->PostAttach();
		}
	}

	virtual void CopyToImage(UIImage& image, GdkPixbuf* pixBuf) override
	{
		GtkUIImage* native = (GtkUIImage*)image.mImpl;
		native->CopyToImage(pixBuf);
	}

	virtual void StackSetPageIndex(UIStackContainer& stack, int pageIndex) override
	{
		GtkUIStackContainer* native = (GtkUIStackContainer*)stack.mImpl;
		native->SetPageIndex(pageIndex);
	}

	virtual void DebugLogDimensions(UIControl* control) override
	{
		GtkUIControl* native = (GtkUIControl*)control->mImpl;
		native->DebugLogDimensions();
	}

	GtkWidget* GetWidgetForControl(UIControl* control)
	{
		GtkUIControl* native = (GtkUIControl*)control->mImpl;
		return native->GetWidget();
	}

	virtual unsigned long GetWindowID(UIControl* control) override
	{
		GtkWidget* gtkWidget = GetWidgetForControl(control);

		// ensure widget is realized before we call gtk_widget_get_window()
		// otherwise we'll definitely get null
		assert(gtk_widget_get_realized(gtkWidget)); 
		
		GdkWindow* gdkWindow = gtk_widget_get_window(gtkWidget);
		if (GDK_IS_X11_WINDOW(gdkWindow))
			return GDK_WINDOW_XID(gdkWindow);

		return -1;
	}

	virtual GtkWidget* HackGetWidget(UIControl* control) override
	{
		return GetWidgetForControl(control);
	}

	// when a browser is up this can seems to cause cycles in GtkKeyPressed()
	// eg. keyval = GDK_KEY_Z
	virtual void SendKey(UIControl* control, uint keyval) override
	{
		GtkUIControl* native = (GtkUIControl*)control->mImpl;
		GtkWidget* widget = native->GetWidget();

		SendKey(widget, GDK_KEY_PRESS,   keyval);
		SendKey(widget, GDK_KEY_RELEASE, keyval);
	}

	virtual void SetFocus(GtkWindow* window) override
	{
		gtk_window_present(window);
	}

	virtual UIDialog* CreateModalDialog(const UIDialog::Setup& setup) override
	{
		assert(mMainWindow);

		if (mModalDialog == nullptr)
		{
			mModalDialog = new GTKUIDialog(setup, mMainWindow, this);
			return mModalDialog;
		}

		return nullptr;
	}

	virtual void SetDialogLabel(UIDialog* dialog, const char* text) override
	{
		dialog->SetLabel(text);
	}

	virtual void CloseDialog(UIDialog* dialog) override
	{
		assert(dialog);
		assert(dialog == mModalDialog);

		// note: delete of 'dialog' is queued inside here, so we mustn't do it here
		dialog->Closed();

		// note: for similar reasons, clearing the pointer is technically wrong:
		// the dialog still exists until the dialog has ticked.
		mModalDialog = nullptr;
	}

	virtual void Tick() override
	{
		GTKUIDialog::Static_Tick();
	}

	virtual UIFactory* GetFactory() override
	{
		return mFactory;
	}

private:
	void SendKey(GtkWidget* widget, GdkEventType type, guint keyval)
	{
		// force the event to take a reference to the window, 
		// otherwise it frees the window when we free the event
		// and we die in the main loop
		GdkWindow* window = gtk_widget_get_window(widget);
		if (!window)
			return;
		g_object_ref(window);

		// lots of the links are for python code, we can use guesswork to get it working in c
		// 
		// https://stackoverflow.com/questions/6796191/how-to-send-key-events-to-webkit-webview-control
		// - my starting point
		// https://discourse.gnome.org/t/send-keyboard-event-to-gtk-window/19035/8
		// - how to actually send the message (didn't work for me, and evidently annoyed ebassi)
		// https://discourse.gnome.org/t/generating-gdk-gtk-keyboard-events-programmatically/11020/3
		// - the warning i got led me here, which indicates you need ot set the device
		// - the final post looks like how you deal with more complicated keys
		GdkDisplay* display = gdk_display_get_default();
		GdkSeat* seat = gdk_display_get_default_seat(display);
		GdkDevice* device = gdk_seat_get_keyboard(seat);

		GdkEvent* event = gdk_event_new(type);
		GdkEventKey& key = event->key;
		key.window = window;
		key.keyval = keyval;
		key.time = (guint32)g_get_real_time();

		#if 0 // matching values from manually pressing z
		if (keyval == GDK_KEY_Z)
		{
			key.time = 0;
			key.keyval = 122;
			key.length = 1;
			key.string = g_strdup("z");
			key.hardware_keycode = 52;
		}
		else if (keyval == GDK_KEY_R)
		{
			key.time = 0;
			key.keyval = 114;
			key.length = 1;
			key.string = g_strdup("r");
			key.hardware_keycode = 27;
		}
		#endif

		//key.send_event = TRUE; // doesn't seem to be necessary
		gdk_event_set_device(event, device);

		// https://stackoverflow.com/questions/1557025/create-and-emit-gtk-signal
		// - the method name
		// https://docs.gtk.org/gobject/func.signal_emit_by_name.html
		// - "Parameters to be passed to the signal, followed by a location for the return value ..."
		// https://docs.gtk.org/gtk3/signal.Widget.key-press-event.html
		// - the function prototype, which indicates the return type buffer we need to pass
		gboolean ret = false;
		g_signal_emit_by_name(widget, "key-press-event", event, &ret);

		gdk_event_free(event);

		//printf("sending: %d\n", key.keyval);
	}

private:
	UIFactory* mFactory;
	GtkWindow* mMainWindow = nullptr;
	UIDialog* mModalDialog = nullptr;
};

UIMain* CreateUIMain()
{
	return new GtkUIMain;
}
