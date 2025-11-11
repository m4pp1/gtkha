#pragma once
#include "UI/GTK/Controls/Container/GTKUIContainer.h"

class GtkUIBoxContainer : public GtkUIContainer
{
public:
	GtkUIBoxContainer(const GtkUIFactoryState& globals, const UIBoxContainer& uiState)
		: GtkUIContainer(globals, uiState)
	{
		GtkOrientation gtkOrient = 
			uiState.mOrientation == EOrientation::Horizontal ?
			GTK_ORIENTATION_HORIZONTAL :
			GTK_ORIENTATION_VERTICAL;

		GtkWidget* box = gtk_box_new(gtkOrient, 0);

		mWidget = box;
	}

	void ContainerApply(const UIControl& uiControl, const UIBoxContainer::Setup& setup)
	{
		const UIBoxContainer& uiState = (const UIBoxContainer&)uiControl;
		GtkBox* box = GTK_BOX(mWidget);

		gtk_box_set_spacing(box, setup.mSpacing);
		if (setup.mHomogeneous)
			gtk_box_set_homogeneous(box, true);

		ChildIter<UIBoxContainer::Setup::BoxPacking> iter(setup);
		while(iter.Next())
		{
			#if 0 // removing: this is causing breaks when a LinearLayoutNode adds a UIFrame. its presence implies something didn't specify valid packing
			if (childNative->IsContainer())
			{
				// Note: packing parameters will be ignored
				gtk_container_add(GTK_CONTAINER(mWidget), iter.mWidget);
			}
			else
			#endif
			{
				gtk_box_pack_start(
					box, iter.mWidget, 
					iter.mPacking->mExpand, iter.mPacking->mFill, iter.mPacking->mPadding);
			}
		}
	}
};

