#include "UI/GTK/GTKUIMain.h"
#include "UI/GTK/GTKUIFactory.h"
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/Controls/GTKUIGridContainer.h"
#include "UI/GTK/Controls/GTKUIBoxContainer.h"
#include "UI/GTK/Controls/GTKUIStackContainer.h"
#include "UI/GTK/Controls/GTKUIFrameContainer.h"
#include "UI/GTK/Controls/GTKUIImage.h"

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
		GtkUIFrame* native = (GtkUIFrame*)container.mImpl;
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

	virtual void SetFocus(GtkWindow* window) override
	{
		gtk_window_present(window);
	}

	virtual UIFactory* GetFactory() override
	{
		return mFactory;
	}

private:
	UIFactory* mFactory;
};

UIMain* CreateUIMain()
{
	return new GtkUIMain;
}
