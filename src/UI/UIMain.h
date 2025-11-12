#pragma once
#include "common.h"
#include "UI/UIControl.h"

struct UIImage;
class  UIFactory;

typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable
typedef struct _GtkWindow GtkWindow; // not ideal, but it's a step forward for SetFocus()


class UIMain
{
public:
	UIMain() {}
	virtual ~UIMain() {}

	virtual void DebugLogBackend() = 0; // call from GtkActivate()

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

	virtual unsigned long GetWindowID(UIControl* control) = 0;
	virtual void SendKey(UIControl* control, uint keyval) = 0;
	virtual void SetFocus(GtkWindow* window) = 0;

	virtual UIFactory* GetFactory() = 0;
};
