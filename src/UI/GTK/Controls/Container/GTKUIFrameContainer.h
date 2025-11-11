#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUIFrame : public GtkUIControl
{
public:
	GtkUIFrame(const GtkUIFactoryState& globals, const UIFrameContainer& uiState, const UIFrameContainer::Setup* setup)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* frame = gtk_frame_new(nullptr);

		// yalign doesn't seem to work, i don't need it so i'm ignoring that for now
		constexpr float center = 0.5f;
		gtk_frame_set_label_align(GTK_FRAME(frame), center, center);

		mWidget = frame;

		if (setup)
			ContainerApply(uiState, *setup);
	}

	void ContainerApply(const UIControl& uiControl, const UIFrameContainer::Setup& setup)
	{
		const UIFrameContainer& uiState = (const UIFrameContainer&)uiControl;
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

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UIFrameContainer& frame = UICast::ToFrameContainer(control);

		GtkUIControl::CopyNativeToUIControl(frame);
	}
	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UIFrameContainer& frame = UICast::ToFrameContainer(control);
		const char* text = frame.mLabel.mText;

		GtkUIControl::CopyUIControlToNative(frame);

		if (strlen(text))
			gtk_frame_set_label(GTK_FRAME(mWidget), text);
		else
			gtk_frame_set_label(GTK_FRAME(mWidget), nullptr);
	}
};
