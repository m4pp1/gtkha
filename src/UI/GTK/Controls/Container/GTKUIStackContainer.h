#pragma once
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/Controls/Util/Sidebar.h"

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
