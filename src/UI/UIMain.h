#pragma once
#include "common.h"
#include "UI/UIControl.h"
#include "UI/UIDialog.h"

struct UIImage;
class  UIFactory;

typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable
typedef struct _GtkWindow GtkWindow; // not ideal, but it's a step forward for SetFocus()
typedef struct _GtkWidget GtkWidget;

class UIMain
{
public:
	UIMain() {}
	virtual ~UIMain() {}

	virtual void DebugLogBackend() = 0; // call from GtkActivate()

	virtual void SetMainWindow(GtkWindow* mainWindow) = 0;

	typedef std::vector<UIControl*> TControlArray;

	virtual bool ControlNeedsContainerAdd(UIControl* control) const = 0;

	virtual void CopyNativeToUIControl(TControlArray& Controls) = 0;
	virtual void CopyUIControlToNative(const TControlArray& Controls) = 0;
	virtual void ApplyLayout(TControlArray& Controls) = 0;
	virtual void ContainerApply(UIBoxContainer& container, const UIBoxContainer::Setup& setup) = 0;
	virtual void ContainerApply(UIGridContainer& container, const UIGridContainer::Setup& setup) = 0;
	virtual void ContainerApply(UIStackContainer& container, const UIStackContainer::Setup& setup) = 0;
	virtual void ContainerApply(UIFrameContainer& container, const UIFrameContainer::Setup& setup) = 0;
	virtual void ContainerApply(UIScrollableContainer& container, const UIScrollableContainer::Setup& setup) = 0;
	virtual void PostAttach(TControlArray& Controls) = 0;

	virtual void CopyToImage(UIImage& image, GdkPixbuf* pixBuf) = 0;
	virtual void StackSetPageIndex(UIStackContainer& stack, int pageIndex) = 0;
	virtual void DebugLogDimensions(UIControl* control) = 0;

	// pure filth: for violating gtk abstraction
	virtual GtkWidget* HackGetWidget(UIControl* control) = 0;

	virtual unsigned long GetWindowID(UIControl* control) = 0;
	virtual void SendKey(UIControl* control, uint keyval) = 0;
	virtual void SetFocus(GtkWindow* window) = 0;

	// dialog interface, no queueing is implemented so call from main thread
	virtual UIDialog* CreateModalDialog(const UIDialog::Setup& setup) = 0;
	virtual void SetDialogLabel(UIDialog* dialog, const char* text) = 0;
	virtual void CloseDialog(UIDialog* dialog) = 0;

	virtual void Tick() = 0;

	virtual UIFactory* GetFactory() = 0;
};
