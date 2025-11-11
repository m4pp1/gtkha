#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUIGridContainer : public GtkUIControl
{
public:
	GtkUIGridContainer(const GtkUIFactoryState& globals, const UIGridContainer& uiState, const UIGridContainer::Setup* setup)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* grid = gtk_grid_new();

		gtk_grid_set_row_spacing(GTK_GRID(grid), 2);
		gtk_grid_set_column_spacing(GTK_GRID(grid), 2);

		mWidget = grid;

		if (setup)
			ContainerApply(uiState, *setup);
	}

	void ContainerApply(const UIControl& uiControl, const UIGridContainer::Setup& setup)
	{
		const UIGridContainer& uiState = (const UIGridContainer&)uiControl;
		GtkGrid* parentWidget = GTK_GRID(mWidget);

		int numColumns = 0;
		for(const UIContainer::Setup::Child& child : setup.mChildren)
		{
			UIGridContainer::Setup::CellPacking& packing = *((UIGridContainer::Setup::CellPacking*)child.mPacking);
			numColumns = std::max(packing.mColumn + 1, numColumns);
		}

		std::vector<int> row; // row number for each of the columns
		for(int i = 0; i < numColumns; ++i)
			row.push_back(0);

		for(const UIContainer::Setup::Child& child : setup.mChildren)
		{
			UIControl* childControl = child.mControl;
			GtkUIControl* childNative = (GtkUIControl*)childControl->mImpl;
			GtkWidget* childWidget = childNative->GetWidget();

			// https://stackoverflow.com/questions/19072217/python3-gtk3-gtkgrid-expanding
			// we'd like children of the grid (the cells) to expand by default, otherwise 
			// - the grid doesn't fill its parent
			// - it's not possible to set things to expand deeper down
			gtk_widget_set_hexpand(childWidget, TRUE);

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
	}

	virtual bool IsContainer() const override
	{
		return true;
	}
};

