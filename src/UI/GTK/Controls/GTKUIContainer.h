#pragma once
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/Controls/Util/Sidebar.h"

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

class GtkUIStackContainer : public GtkUIControl
{
public:
	GtkUIStackContainer(const GtkUIFactoryState& globals, const UIStackContainer& uiState, const UIStackContainer::Setup* setup)
		: GtkUIControl(globals, uiState)
	{
		//GtkWidget* attachParent = (GtkWidget*)globals.mAttachParent.mData; // normally attachment would be done in ApplyLayout() - for now, match original code

		// mainly code moved from: void StackLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)

		mSidebar = Sidebar::Static_Create();

		// stack: afaics one uber high page which the sidebar scrolls to individual pages of
		mStack = gtk_stack_new();
		assert(mStack);
		gtk_stack_set_transition_type(GTK_STACK(mStack), GTK_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);

		// the stack selects children, so put it inside a scrollable (it should be a child of rscroll)
		GtkWidget* rscroll = gtk_scrolled_window_new(nullptr, nullptr);
		gtk_container_add(GTK_CONTAINER(rscroll), mStack);

GtkWidget* ret;		
		if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
		{
			// use 'spacing' rather than giving 'padding' values to pack functions
			// - padding is adding to both eddges, so if you specify it on both items
			//   we get double padding in the middle
			// - technically the terminal item should be added with pack_end() instead
			//   but since we get padding both sides regardless, that doesn't change anything
			gtk_box_set_spacing(GTK_BOX(hbox), 5);

			// add things to hbox
			gtk_box_pack_start(GTK_BOX(hbox), mSidebar->mRoot, false, false, 0);
			gtk_box_pack_start(GTK_BOX(hbox), rscroll, true, true, 0); // consume all remaining space

			#if 0 // afaics we don't need this: providing mWidget is our root, the parent will add us (possibly the fill options are wrong, but that's a side issue)
			// add the hbox to the vbox (expanded to max remaining size and filling)
			gtk_box_pack_start(GTK_BOX(attachParent), hbox, true, true, 0);
			#endif

ret = hbox;			
		}

#if 0
		// mWidget will be used by GtkUIFactory::InitAttach() to get the GtkWidget to add children to.
		// unusually, this is not the topmost object (which is the hbox)
		mWidget = mStack;
#else
		// return the topmost item
		// the comment about InitAttach() above is correct, but afaics we can just leave globals.mAttachParent unset
		// as we'll be setting it in StackLayoutNode::PopulateNodePreChildCustom() anyway
		mWidget = ret;
#endif		

		if (setup)
			ContainerApply(uiState, *setup);
	}
	~GtkUIStackContainer()
	{
		delete mSidebar;
	}

	// mainly code from: StackLayoutNode::PopulateNodePreChildCustom()
	// unusually this also _creates_ controls
	void ContainerApply(const UIControl& uiControl, const UIStackContainer::Setup& setup)
	{
		const UIStackContainer& uiState = (const UIStackContainer&)uiControl;
		
		// create a box widget per page
		for(const UIStackContainer::Setup::Page& page : setup.mPages)
		{
			const char* pageName = page.mPageName.c_str();
			printf("add page %s\n", pageName);

			// create a container
			GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
			assert(vbox);

			// add vbox to stack
			gtk_stack_add_titled(GTK_STACK(mStack), vbox, pageName, pageName);

			// register with sidebar
			mSidebar->AddRow(mStack, pageName, page.mPageIcon);

			// save for next pass
			mPageBox.push_back(vbox);
		}

		// iterate children and add them to their corresponding page
		// (afaics the children are also containers; grid or linear)
		for(const UIContainer::Setup::Child& child : setup.mChildren)
		{
			UIControl* childControl = child.mControl;
			GtkUIControl* childNative = (GtkUIControl*)childControl->mImpl;
			GtkWidget* childWidget = childNative->GetWidget();

			UIStackContainer::Setup::PagePacking& packing = *((UIStackContainer::Setup::PagePacking*)child.mPacking);
			GtkWidget* parentWidget = mPageBox[packing.mPageIndex];

			// see comment in GtkUIBoxContainer::ApplyLayout()
			GtkWidget* childParent = gtk_widget_get_parent(childWidget);
			assert(!childParent);

			#if 0
			gtk_container_add(GTK_CONTAINER(parentWidget), childNative->GetWidget());
			#else
			if (GTK_IS_BOX(parentWidget))
				gtk_box_pack_start(GTK_BOX(parentWidget), childNative->GetWidget(), true, true, 0);
			else
				gtk_container_add(GTK_CONTAINER(parentWidget), childNative->GetWidget());
			#endif
		}
	}

	void SetPageIndex(int index)
	{
		GtkWidget* pageWidget = mPageBox[index];
		mSidebar->SelectRowByWidget(pageWidget);

		#if 0
		// debug code to dump the dimensions of the right-hand side part of the stack
		// note:
		// - the only method i have of triggering this code to change the yaml's sfTwist clickCmd to !twistClicked.
		//   since the page isn't yet visible, this code will only return useful data on its second call
		//   (ie. after the page change has happened)
		// - for horrible reasons, the y is relative to what Windows refers to as the 'client area' of the window,
		//   ie. the area inside the window decorations (eg. title bar).
		//   ie. if you want screen space you have to add on the title bar height and the pi's taskbar height.
		//   the best i have is to work this out by eye. detail of attempts:
		//   - i didn't bother trying to work out the title bar height as the taskbar height was hellish enough.
		//   - if you call gtk_widget_get_toplevel() you get the same as 'gApplicatonState.mWindow'
		//     and while we can iterate gdk_screen_get_toplevel_windows(), we get two, 
		//     and their gdk_window_get_position() has a y of 0.
		//     there is also the concept of the 'gdk_get_default_root_window' but this was also at y=0
		//   - i'd have expected getting the gdk_monitor_get_workarea() would have meant we got the area less
		//     the taskbar, as again there are comparable concepts on Windows, but it just returns the full screen.
		//     idk if the error here is in my understanding, in the pi's taskbar implementation, or a problem with
		//     wayland (which the ext-zones protocol looks like it's very gradually progressing towards being useful)

		GtkWidget* rootWidget = gtk_widget_get_toplevel(pageWidget); // matches 'gApplicatonState.mWindow'

		gint width, height;
		GtkAllocation* alloc = g_new(GtkAllocation, 1);
		gtk_widget_get_allocation(pageWidget, alloc);
		width = alloc->width;
		height = alloc->height;
		g_free(alloc);

		// - this method is only called when we receive a camera event
		//   i faked it by hacking the yaml so instead of calling !sparkfun_twistClick it calls !twistClicked
		// - get screenspace dimensions of page, per https://stackoverflow.com/a/2089257
		gint wx, wy;
		gtk_widget_translate_coordinates(pageWidget, rootWidget, 0, 0, &wx, &wy);
		printf("TL: %d,%d\n", wx, wy);

		gtk_widget_translate_coordinates(pageWidget, rootWidget, width, height, &wx, &wy);
		printf("BR: %d,%d\n", wx, wy);
		#endif

		//gdk_window_get_origin (gtk_widget_get_window (pageWidget), &wx, &wy);
	}

	virtual void ConnectSignals(void* callbackData) override
	{
		// note: Sidebar::Static_Create() already contains a g_signal_connect() call
		// hopefully it's ok not to move it here

		// apply a *second* row_selected hook to this object
		// - probably we should just move the Sidebar code into this object and we can unify this
		// - we'd also normally connect this to mWidget, but that is our hbox
		//   and we're actually interested in hooking the listbox
		g_signal_connect(mSidebar->mListbox, "row_selected", G_CALLBACK(Static_RowSelected), callbackData);
	}

	virtual bool IsContainer() const override
	{
		return true;
	}

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UIStackContainer& stackContainer = UICast::ToStackContainer(control);

		GtkListBoxRow* row = gtk_list_box_get_selected_row(GTK_LIST_BOX(mSidebar->mListbox));
		gint index = gtk_list_box_row_get_index(row);

		stackContainer.mSelection.Set(index);
	}

	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UIStackContainer& stackContainer = UICast::ToStackContainer(control);

		// currently unnecessary
	}

private:
	static void Static_RowSelected(GtkListBox* listbox, GtkListBoxRow* row, gpointer userData)
	{
		// relay the message to StackLayoutNode::Static_Control_Callback()
		// - see the note above about the value of mWidget, we'll just pass the object we have to hand.
		// - the important part is to ensure we pass along the userData originally supplied to our
		//   ConnectSignals() call (the StackLayoutNode* which needs to respond)
		Static_SendMessage(GTK_WIDGET(listbox), userData);
	}

	std::vector<GtkWidget*> mPageBox;

	Sidebar* mSidebar = nullptr;
	GtkWidget* mStack = nullptr;
};
