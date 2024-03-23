#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUIBoxContainer : public GtkUIControl
{
public:
	GtkUIBoxContainer(const GtkUIFactoryState& globals, const UIBoxContainer& uiState, const UIBoxContainer::Setup* setup)
		: GtkUIControl(globals, uiState)
        , mSetup(setup)
	{
        GtkOrientation gtkOrient = 
            mSetup->mOrientation == UIBoxContainer::Setup::EOrientation::Horizontal ?
            GTK_ORIENTATION_HORIZONTAL :
            GTK_ORIENTATION_VERTICAL;

		GtkWidget* box = gtk_box_new(gtkOrient, mSetup->mSpacing);

		mWidget = box;
	}

	virtual void ApplyLayout(const UIControl& uiControl, std::vector<UIControl*>& controls) override
    {
        const UIBoxContainer& uiState = (const UIBoxContainer&)uiControl;
        GtkBox* parentWidget = GTK_BOX(mWidget);

        for(const UIContainer::Setup::Child& child : mSetup->mChildren)
        {
            UIControl* childControl = controls[child.mControlIndex];
            GtkUIControl* childNative = (GtkUIControl*)childControl->mImpl;
            GtkWidget* childWidget = childNative->GetWidget();

            UIBoxContainer::Setup::BoxPacking& packing = *((UIBoxContainer::Setup::BoxPacking*)child.mPacking);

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

        delete mSetup;
        mSetup = nullptr;
    }

	virtual bool IsContainer() const override
    {
        return true;
    }

private:
    const UIBoxContainer::Setup* mSetup;
};
