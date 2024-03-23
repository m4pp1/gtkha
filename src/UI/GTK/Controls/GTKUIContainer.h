#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUIBoxContainer : public GtkUIControl
{
public:
	GtkUIBoxContainer(const GtkUIFactoryState& globals, const UIBoxContainer& uiState)
		: GtkUIControl(globals, uiState)
	{
        GtkOrientation gtkOrient = 
            uiState.mOrientation == UIBoxContainer::EOrientation::Horizontal ?
            GTK_ORIENTATION_HORIZONTAL :
            GTK_ORIENTATION_VERTICAL;

		GtkWidget* box = gtk_box_new(gtkOrient, uiState.mSpacing);

		mWidget = box;
	}

	virtual void ApplyLayout(const UIControl& uiControl, std::vector<UIControl*>& controls) override
    {
        GtkUIControl::ApplyLayout(uiControl, controls);

        const UIBoxContainer& uiState = (const UIBoxContainer&)uiControl;
        GtkBox* parentWidget = GTK_BOX(mWidget);

        for(const UIContainer::Child& child : uiState.mChildren)
        {
            UIControl* childControl = controls[child.mControlIndex];
            GtkUIControl* childNative = (GtkUIControl*)childControl->mImpl;
            GtkWidget* childWidget = childNative->GetWidget();

            UIBoxContainer::BoxPacking& packing = *((UIBoxContainer::BoxPacking*)child.mPacking);

            if (childNative->IsContainer())
            {
                // Note: packing parameters will be ignored
                gtk_container_add(GTK_CONTAINER(mWidget), childNative->GetWidget());
            }
            else
            {
                gtk_box_pack_start(
                    parentWidget, childWidget, 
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
