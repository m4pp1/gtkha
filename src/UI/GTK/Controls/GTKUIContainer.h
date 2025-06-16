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
			mSetup->mOrientation == EOrientation::Horizontal ?
			GTK_ORIENTATION_HORIZONTAL :
			GTK_ORIENTATION_VERTICAL;

		GtkWidget* box = gtk_box_new(gtkOrient, mSetup->mSpacing);
		if (mSetup->mHomogeneous)
			gtk_box_set_homogeneous(GTK_BOX(box), true);

		mWidget = box;
	}

	virtual void ApplyLayout(const UIControl& uiControl) override
	{
		const UIBoxContainer& uiState = (const UIBoxContainer&)uiControl;
		GtkBox* parentWidget = GTK_BOX(mWidget);

		for(const UIContainer::Setup::Child& child : mSetup->mChildren)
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

class GtkUIGridContainer : public GtkUIControl
{
public:
	GtkUIGridContainer(const GtkUIFactoryState& globals, const UIGridContainer& uiState, const UIGridContainer::Setup* setup)
		: GtkUIControl(globals, uiState)
		, mSetup(setup)
	{
		GtkWidget* grid = gtk_grid_new();

		gtk_grid_set_row_spacing(GTK_GRID(grid), 2);
		gtk_grid_set_column_spacing(GTK_GRID(grid), 2);

		mWidget = grid;
	}

	virtual void ApplyLayout(const UIControl& uiControl) override
	{
		const UIGridContainer& uiState = (const UIGridContainer&)uiControl;
		GtkGrid* parentWidget = GTK_GRID(mWidget);

		int numColumns = 0;
		for(const UIContainer::Setup::Child& child : mSetup->mChildren)
		{
			UIGridContainer::Setup::CellPacking& packing = *((UIGridContainer::Setup::CellPacking*)child.mPacking);
			numColumns = std::max(packing.mColumn + 1, numColumns);
		}

		std::vector<int> row; // row number for each of the columns
		for(int i = 0; i < numColumns; ++i)
			row.push_back(0);

		for(const UIContainer::Setup::Child& child : mSetup->mChildren)
		{
			UIControl* childControl = child.mControl;
			GtkUIControl* childNative = (GtkUIControl*)childControl->mImpl;
			GtkWidget* childWidget = childNative->GetWidget();

			UIGridContainer::Setup::CellPacking& packing = *((UIGridContainer::Setup::CellPacking*)child.mPacking);
			int colIdx = packing.mColumn;
			int rowIdx = row[colIdx];

			// see comment in GtkUIBoxContainer::ApplyLayout()
			GtkWidget* childParent = gtk_widget_get_parent(childWidget);
			assert(!childParent);

			gtk_grid_attach(parentWidget, childWidget, colIdx, rowIdx, 1, 1);

			childNative->SetNeedsAdd(false);

			// increase column for this row
			row[colIdx]++;
		}

		delete mSetup;
		mSetup = nullptr;
	}

	virtual bool IsContainer() const override
	{
		return true;
	}

private:
	const UIGridContainer::Setup* mSetup;
};
