#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUIBoxContainer : public GtkUIControl
{
public:
	GtkUIBoxContainer(const GtkUIFactoryState& globals, const UIBoxContainer& uiState, const UIBoxContainer::Setup* setup)
		: GtkUIControl(globals, uiState)
	{
		GtkOrientation gtkOrient = 
			uiState.mOrientation == EOrientation::Horizontal ?
			GTK_ORIENTATION_HORIZONTAL :
			GTK_ORIENTATION_VERTICAL;

		GtkWidget* box = gtk_box_new(gtkOrient, 0);

		mWidget = box;

		if (setup)
			ContainerApply(uiState, *setup);
	}

	void ContainerApply(const UIControl& uiControl, const UIBoxContainer::Setup& setup)
	{
		const UIBoxContainer& uiState = (const UIBoxContainer&)uiControl;
		GtkBox* box = GTK_BOX(mWidget);

		gtk_box_set_spacing(box, setup.mSpacing);
		if (setup.mHomogeneous)
			gtk_box_set_homogeneous(box, true);

		for(const UIContainer::Setup::Child& child : setup.mChildren)
		{
			UIControl* childControl = child.mControl;
			GtkUIControl* childNative = (GtkUIControl*)childControl->mImpl;
			GtkWidget* childWidget = childNative->GetWidget();

			UIBoxContainer::Setup::BoxPacking& packing = *((UIBoxContainer::Setup::BoxPacking*)child.mPacking);

			// check for 'child has already had a parent assigned'
			// - the child should not have already been parented
			// - search GetNeedsAdd(), eg. Chooser has a container hierarchy already, we only want to add the top-level widgets,
			//   deeper nodes have already been parented, so shouldn't have been added to mSetup->mChildren[]
			// - potentially we could catch that here (definitely simpler), 
			//   but it feels like they shouldn't have been added in the first place
			GtkWidget* childParent = gtk_widget_get_parent(childWidget);
			assert(!childParent);

			#if 0 // removing: this is causing breaks when a LinearLayoutNode adds a UIFrame. its presence implies something didn't specify valid packing
			if (childNative->IsContainer())
			{
				// Note: packing parameters will be ignored
				gtk_container_add(GTK_CONTAINER(mWidget), childNative->GetWidget());
			}
			else
			#endif
			{
				gtk_box_pack_start(
					box, childWidget, 
					packing.mExpand, packing.mFill, packing.mPadding);
			}

			childNative->SetNeedsAdd(false);
		}
	}

	virtual bool IsContainer() const override
	{
		return true;
	}
};

