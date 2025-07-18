#pragma once
#include "common.h"

struct UIControl;
struct UIImage;
class  UIFactory;

typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable

class UIMain
{
public:
	UIMain() {}
	virtual ~UIMain() {}

	typedef std::vector<UIControl*> TControlArray;

	virtual bool ControlNeedsContainerAdd(UIControl* control) const = 0;

	virtual void CopyNativeToUIControl(TControlArray& Controls) = 0;
	virtual void CopyUIControlToNative(const TControlArray& Controls) = 0;
	virtual void ApplyLayout(TControlArray& Controls) = 0;
	virtual void PostAttach(TControlArray& Controls) = 0;

	virtual void CopyToImage(UIImage& image, GdkPixbuf* pixBuf) = 0;

	virtual UIFactory* GetFactory() = 0;
};
