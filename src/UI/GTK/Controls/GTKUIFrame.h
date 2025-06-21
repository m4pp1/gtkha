#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUIFrame : public GtkUIControl
{
public:
	GtkUIFrame(const GtkUIFactoryState& globals, const UIFrame& uiState, const UIFrame::Setup* setup)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* frame = gtk_frame_new(nullptr);

		mWidget = frame;

		if (setup)
			ContainerApply(uiState, *setup);
	}

	void ContainerApply(const UIControl& uiControl, const UIFrame::Setup& setup)
	{
		const UIBoxContainer& uiState = (const UIBoxContainer&)uiControl;
		//GtkFrame* parentWidget = GTK_FRAME(mWidget);

		for(const UIContainer::Setup::Child& child : setup.mChildren)
		{
			UIControl* childControl = child.mControl;
			GtkUIControl* childNative = (GtkUIControl*)childControl->mImpl;
			GtkWidget* childWidget = childNative->GetWidget();

			gtk_container_add(GTK_CONTAINER(mWidget), childNative->GetWidget());

			childNative->SetNeedsAdd(false);
		}
	}

	virtual bool IsContainer() const override
	{
		return true;
	}
};
