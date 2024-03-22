#pragma once
#include "UI/GTK/GTKUIControl.h"
#include <gtk/gtk.h>

class GtkUIBoxContainer : public GtkUIControl
{
public:
	GtkUIBoxContainer(const GtkGlobals& globals, int propertyID, const UIBoxContainer& uiState)
		: GtkUIControl(globals, uiState)
	{
        GtkOrientation gtkOrient = 
            uiState.mOrientation == UIBoxContainer::EOrientation::Horizontal ?
            GTK_ORIENTATION_HORIZONTAL :
            GTK_ORIENTATION_VERTICAL;

		GtkWidget* box = gtk_box_new(gtkOrient, uiState.mSpacing);

		mWidget = box;
	}

	virtual void ApplyLayout(const UIControl& uiControl, std::vector<GtkUIControl*>& nativeControls) override
    {
        const UIBoxContainer& uiState = (const UIBoxContainer&)uiControl;
        GtkBox* parentWidget = GTK_BOX(mWidget);

        for(const UIContainer::Child& child : uiState.mChildren)
        {
            GtkUIControl* childControl = nativeControls[child.mControlIndex];
            GtkWidget* childWidget = childControl->GetWidget();

            UIBoxContainer::BoxPacking& packing = *((UIBoxContainer::BoxPacking*)child.mPacking);

            if (childControl->IsContainer())
            {
                // Note: packing parameters will be ignored
                gtk_container_add(GTK_CONTAINER(mWidget), childControl->GetWidget());
            }
            else
            {
                gtk_box_pack_start(
                    parentWidget, childWidget, 
                    packing.mExpand, packing.mFill, packing.mPadding);
            }

            childControl->SetNeedsAdd(false);
        }
    }

	virtual bool IsContainer() const override
    {
        return true;
    }
};
