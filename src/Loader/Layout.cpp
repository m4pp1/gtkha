/*
 * Original goal was just to make it quick to add pages and components to those pages.
 * Now aiming at more control over layout on individual pages and to generally 
 * improve the loading process (e.g. so gutter and pager require less custom flow).
 * 
 * The outer levels of the layout tend to contain grouping, while the inner parts
 * describe 'Device's to create, which merely consume their child data as inputs
 * rather than being literal control definitions we get in the outer parts.
 *
 * Currently contains gtk code, where it would ideally use UIControl abstraction.
 */

#include "Loader/Layout.h"
#include "Loader/Main.h"
#include "Loader/Sidebar.h"
#include "Device/Live/LiveDevice.h"
#include "Device/BaseClasses/Device.h"
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIMain.h"
#include "UI/UIMain.h"
#include "UINode/UINode.h"
#include "Util/atoi_safe.h"

//
// LayoutLoad: create LayoutNodes from HNodes. recursively calls functions to simulate a schema
//

LayoutNode* gRoot;
static UIMain* gUIMain; // clumsy

static void LayoutLoad_Fail(const HNode* hNode)
{
	assertm(false, "unrecognised node type %s at %s\n", hNode->mName.c_str(), hNode->GetID());
}

static void LayoutLoad_Grid(const HNode* hNode, GridLayoutNode* lNode, const LayoutNode::InitData& init);

static void LayoutLoad_Device(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init)
{
	if (lNode)
		;
	else
		LayoutLoad_Fail(hNode);
}

static void LayoutLoad_Separator(const HNode* hNode, SeparatorLayoutNode* lNode, const LayoutNode::InitData& init)
{
}

static void LayoutLoad_UINode(const HNode* hNode, UINode* lNode, const LayoutNode::InitData& init)
{
}

static void LayoutLoad_Linear(const HNode* hNode, LinearLayoutNode* lNode, const LayoutNode::InitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "grid")
			LayoutLoad_Grid(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LayoutLoad_Linear(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else if (UINode::Static_IsValid(hNodeChild, lNode, init))
			LayoutLoad_UINode(hNodeChild, UINode::Static_CreateChildFrom(hNodeChild, lNode, init), init);
		else
			LayoutLoad_Device(hNodeChild, lNode->CreateChild<DeviceLayoutNode>(hNodeChild, init), init);
	}
}

#ifdef FLAT_GRID
static void LayoutLoad_Grid(const HNode* hNode, GridLayoutNode* lNode, const LayoutNode::InitData& init)
{
	int columnIndex = 0;
	for(const HNode* hNodeColumn : hNode->mChildren)
	{
		assert(hNodeColumn->mName == "col");
		for(const HNode* hNodeCell : hNodeColumn->mChildren)
		{
			//assert(hNodeColumn->mName == "whatever device uses"); << it's too varied to know
			DeviceLayoutNode* deviceLayoutNode = lNode->CreateChild<DeviceLayoutNode>(hNodeCell, init);
			LayoutLoad_Device(hNodeCell, deviceLayoutNode, init);
			lNode->mChildToColumn.emplace(deviceLayoutNode, columnIndex);
		}
		++columnIndex;
	}
}
#else
static void LayoutLoad_GridColumn(const HNode* hNode, GridColumnLayoutNode* lNode, const LayoutNode::InitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		LayoutLoad_Device(hNodeChild, lNode->CreateChild<DeviceLayoutNode>(hNodeChild, init), init);
	}
}

static void LayoutLoad_Grid(const HNode* hNode, GridLayoutNode* lNode, const LayoutNode::InitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "col")
			LayoutLoad_GridColumn(hNodeChild, lNode->CreateChild<GridColumnLayoutNode>(hNodeChild, init), init);
		else
			LayoutLoad_Fail(hNodeChild);
	}
}
#endif

static void LayoutLoad_Stack(const HNode* hNode, StackLayoutNode* lNode, const LayoutNode::InitData& init)
{
	lNode->mPageData.resize(hNode->mChildren.size());
	int childIndex = 0;
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		StackLayoutNode::PageData& pageData = lNode->mPageData[childIndex++];
		if (hNodeChild->GetValue("pageName"))
		{
			pageData.mPageName = hNodeChild->GetValue("pageName");
			pageData.mPageIcon = hNodeChild->GetValue("pageIcon");
		}
		else
			assertm(false, "children of stack should have pageName");

		if (hNodeChild->mName == "grid")
			LayoutLoad_Grid(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LayoutLoad_Linear(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else
			LayoutLoad_Fail(hNode);
	}
}

void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init)
{
	gRoot = lNode;

	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "stack")
			LayoutLoad_Stack(hNodeChild, lNode->CreateChild<StackLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "grid")
			LayoutLoad_Grid(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LayoutLoad_Linear(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "separator")
			LayoutLoad_Separator(hNodeChild, lNode->CreateChild<SeparatorLayoutNode>(hNodeChild, init), init);
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

//
// Populate LayoutNodes (with gtk widgets etc)
//

void Layout_Populate(GtkWidget* parent, GtkCssProvider* provider)
{
	// since we aren't attaching to a UIControl, we'll skip the factory and create an attach directly
	UIAttach attach;
	attach.mData = parent;

	#if 0
	gRoot->PopulateRecursive(attach, provider);
	#else
	gRoot->VisitNodeAndCreateRoot(attach, provider, true);
	#endif
}

#if 0
void LayoutNode::PopulateRecursive(UIAttach& parent, GtkCssProvider* provider)
{
	GtkUIFactoryState globals;
	globals.mAttachParent = parent;
	globals.mProvider = provider;
	// globals.mCallbackParam will be set later

	// give the node the opportunity to specify a custom parent
	// (there are some definite quirks here, along with inconsistencies about globals.mAttachParent)
	PopulateNodeCustom(globals);

	for(LayoutNode* child : mChild)
		child->PostAttach();

	for(LayoutNode* child : mChild)
	{
		UIAttach childParent = globals.mAttachParent;
		PopulateNodePreChildCustom(child, childParent);

		child->PopulateRecursive(childParent, provider);
	}
}
#else
UIControl* LayoutNode::VisitNodeAndCreateRoot(UIAttach& parent, GtkCssProvider* provider, bool isRoot)
{
	UIFactory* uiFactory = gUIMain->GetFactory();

	GtkUIFactoryState globals;
	globals.mAttachParent = parent;
	globals.mProvider = provider;
	// globals.mCallbackParam will be set later

	// create this nodes root
	// - it may be the only UIControl we have
	// - or it may be a UIContainer for the other controls
	UIControl* rootControl = CreateRootControl();
	rootControl->mDebugName = mName;
	mControls.push_back(rootControl);
	//printf("%p setting name %s\n", rootControl->mImpl, mName.c_str());

	if (isRoot)
	{
		// add the rootControl to the current attachParent
		GtkWidget* containerWidget = (GtkWidget*)globals.mAttachParent.mData;
		GtkUIControl* gtkRootControl = (GtkUIControl*)rootControl->mImpl;
		GtkWidget* rootWidget = gtkRootControl->GetWidget();
		bool isBox = false; // clearly this is awful, but we attach at a weird point and i'd like the functionality
		if (Layout_GetType() == LinearLayoutNode::Layout_NodeType)
		{
			LinearLayoutNode* thisLinear = (LinearLayoutNode*)this;
			if (thisLinear->mFill)
				isBox = true;
		}
		if (isBox)
			gtk_box_pack_start(GTK_BOX(containerWidget), rootWidget, true, true, 0);
		else
			gtk_container_add(GTK_CONTAINER(containerWidget), rootWidget);
	}

	// update attach ready for creation of children in CreateControls()
	uiFactory->InitAttach(globals.mAttachParent, rootControl);

	// use the legacy function to create the supplemental controls
	// they add to mControls[], as before
	std::vector<UIControl*> supplementalControls;
	CreateControls(globals, supplementalControls); // note: this also has a return value

	// now we need to recurse to child nodes
	if (UIContainer::Setup* setup = Container_CreateSetup())
	{
		for(UIControl* control : supplementalControls)
			Container_AddChild(setup, nullptr, control); // we don't have a LayoutNode. at best we could pass 'this'

		for(LayoutNode* childNode : mChild)
		{
			UIControl* childRoot = childNode->VisitNodeAndCreateRoot(globals.mAttachParent, provider, false);
			// this is a virtual function
			// - it takes childNode so we can read the packing (assuming LayoutNode can keep its HNode)
			// - it does <something> with childRoot, generally its going to build a Packing
			Container_AddChild(setup, childNode, childRoot);
		}

		Container_AttachChildNodes((UIContainer*)rootControl, setup);
		delete setup;

		// all the container fill logic has moved to GtkUI*Container::ContainerApply()
		// but that means nothing is calling GtkUIControl::ApplyLayout() on them

		#if 0
		printf("%p applying name %s\n", rootControl->mImpl, mName.c_str());
		gUIMain->ApplyLayout(mControls);
		#else // we do miss some nodes this way, but it ensures that names overridden in Container_AddChild() are applied
		for(LayoutNode* childNode : mChild)
		{
			UIControl* childRoot = childNode->mControls[0];

			switch(childNode->Layout_GetType())
			{
			case StackLayoutNode::Layout_NodeType:
			case GridLayoutNode::Layout_NodeType:
			case LinearLayoutNode::Layout_NodeType:
				//printf("%p applying name %s\n", childRoot->mImpl, childRoot->mDebugName.c_str());
				gUIMain->ApplyLayout(childNode->mControls);
				break;
			}
		}
		#endif
	}

	// i'm not supre sure this is the right order, but i think it's roughly consistent with what went before
	PostAttach();

	return rootControl;
}
#endif

void Layout_Free()
{
	delete gRoot;
}

//
// StackLayoutNode
//

#define NEW_STACK

StackLayoutNode::StackLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
	mPackingForParent.mFill = true;
}

StackLayoutNode::~StackLayoutNode()
{
	delete mSidebar;
}

UIControl* StackLayoutNode::CreateRootControl()
{
	UIFactory* uiFactory = gUIMain->GetFactory();
	GtkUIFactoryState dummy;
	uiFactory->SetState(&dummy);

	return uiFactory->CreateStackContainer();
}

UIContainer::Setup* StackLayoutNode::Container_CreateSetup()
{
	UIStackContainer::Setup* setup = new UIStackContainer::Setup;

	for(const PageData& pageData : mPageData)
		setup->AddPage(pageData.mPageName, pageData.mPageIcon);

	return setup;
}

void StackLayoutNode::Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIStackContainer::Setup* containerSetup = (UIStackContainer::Setup*)setup;

	// we don't have a child *index* and the child date is stored in a vector, not a map
	// so just search to find the page index of the given child
	size_t searchIndex = 0;
	for(LayoutNode* searchChild : mChild)
	{
		if (searchChild == childNode)
		{
			childRoot->mDebugName = mPageData[searchIndex].mPageName; // overwrite yaml node name with page name
			//printf("%p stomping name %s\n", childRoot->mImpl, childRoot->mDebugName.c_str());

			containerSetup->AddChild(childRoot, searchIndex);
			return;
		}
		++searchIndex;
	}

	assert(false); // failed to find childNode
}

void StackLayoutNode::Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIStackContainer::Setup* containerSetup = (UIStackContainer::Setup*)setup;
	UIStackContainer* container = (UIStackContainer*)rootControl;

	gUIMain->GetFactory()->ContainerApply(*container, *containerSetup);
}

#if 0
void StackLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
#ifdef NEW_STACK
	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->SetState(&globals); // TODO: fixme - horrible hack so we can call UIFactory::Create() methods, which deref GtkUIFactory::mGlobals, for bad reasons

	UIStackContainer::Setup* setup = new UIStackContainer::Setup();

	// foreach child (the children will be the pages)
	int childIndex = 0;
	for(LayoutNode* child : mChild)
	{
		PageData& pageData = mPageData[childIndex];
		size_t pageIndex = setup->AddPage(pageData.mPageName, pageData.mPageIcon);

		#if 0 // currently we won't get any controls. possibly if we could fix LinearLayoutNode::CreateControls() to make their UIControls, we'd have more consistency and this could work
		// create controls for this child
		// since the child is a container (UIBoxContainer or UIGridContainer) it is still a control
		std::vector<UIControl*> childControls;
		if (child->CreateControls(globals, childControls) == false)
			break;

		// add children as usual
		for(UIControl* control : childControls)
		{
			GtkUIControl* native = (GtkUIControl*)control->mImpl;
			if (native->GetNeedsAdd()) // weird quirk: contained objects have already been added
				setup->AddChild(control, pageIndex);
		}
		#endif

		childIndex++;
	}

	// per LinearLayoutNode::PopulateNodeCustom()...
	// create the container
	UIStackContainer* container = uiFactory->CreateStackContainer(setup);
	mControls.push_back(container);

	// build pages and add child containers
	gUIMain->ApplyLayout(mControls);

	/* GtkUIStackContainer already adds the newly created container to attachParent	(for better or worse)
	// add us to our parent
	// note we modify globals.mAttachParent, but afaics is unused
	GtkWidget* containerParent = (GtkWidget*)globals.mAttachParent.mData;
	uiFactory->InitAttach(globals.mAttachParent, container); // see comment in GtkUIStackContainer ctor, globals.mAttachParent won't be used
	GtkWidget* stack = (GtkWidget*)globals.mAttachParent.mData;
	gtk_container_add(GTK_CONTAINER(containerParent), stack);
	*/

#else
	GtkWidget* attachParent = (GtkWidget*)globals.mAttachParent.mData;

	mSidebar = Sidebar::Static_Create();

	// stack: afaics one uber high page which the sidebar scrolls to individual pages of
	mStack = gtk_stack_new();
	assert(mStack);
	gtk_stack_set_transition_type(GTK_STACK(mStack), GTK_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);

	// the stack selects children, so put it inside a scrollable (it should be a child of rscroll)
	GtkWidget* rscroll = gtk_scrolled_window_new(nullptr, nullptr);
	gtk_container_add(GTK_CONTAINER(rscroll), mStack);

	if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		// add things to hbox
		gtk_box_pack_start(GTK_BOX(hbox), mSidebar->mRoot, false, false, 5);
		gtk_box_pack_start(GTK_BOX(hbox), rscroll, true, true, 0); // consume all remaining space

		// add the hbox to the vbox (expanded to max remaining size and filling)
		gtk_box_pack_start(GTK_BOX(attachParent), hbox, true, true, 0);
	}

	globals.mAttachParent.mData = mStack;
#endif
}

// for each child of the stack (a page), create a custom container to attach to the stack
void StackLayoutNode::PopulateNodePreChildCustom(LayoutNode* child, UIAttach& attach)
{
#ifdef NEW_STACK
	// we've already created the pages
	// but currently there is no way to get the attach point for this child
	// (tbh it's not even clear how to get the data for this child :P)

	// we need some way of determining the index and this evidently still works
	int childIndex = -1;
	for(int i = 0; i < mChild.size(); ++i)
		if (mChild[i] == child)
			childIndex = i;
	assert(childIndex != -1);

	// all we need to do is set attach
	// - everything to do with creating the page has been done
	// - and everything to do with adding controls to it will happen after this point
	assert(mControls.size() == 1); // we should have 1 control and it should be a UIStackContainer
	mControls[0]->mImpl->InitAttachForChild(childIndex, attach);
#else	
	PageData* pageData = nullptr;
	for(int i = 0; i < mChild.size(); ++i)
		if (mChild[i] == child)
			pageData = &mPageData[i];
	assert(pageData);

	const char* pageName = pageData->mPageName.c_str();
	printf("add page %s\n", pageName);

	// create a container
	GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	assert(vbox);

	// add vbox to stack
	gtk_stack_add_titled(GTK_STACK(mStack), vbox, pageName, pageName);

	// register with sidebar
	mSidebar->AddRow(mStack, pageName, pageData->mPageIcon);		

	attach.mData = vbox;
#endif	
}
#endif

//
// SeparatorLayoutNode
//

#if 1
UIControl* SeparatorLayoutNode::CreateRootControl()
{
	UIFactory* uiFactory = gUIMain->GetFactory();
	GtkUIFactoryState dummy;
	uiFactory->SetState(&dummy);

	return uiFactory->CreateSeparator(EOrientation::Vertical); // TODO: one day this will need to serialize (or have knowledge of its parent and infer)
}
#else
void SeparatorLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
#if 0
	GtkWidget* attachParent = (GtkWidget*)globals.mAttachParent.mData;

	GtkWidget* separator = gtk_separator_new(GTK_ORIENTATION_VERTICAL); // TODO: one day this will need to serialize
	gtk_box_pack_start(GTK_BOX(attachParent), separator, false, false, 2);

	globals.mAttachParent.mData = separator;
#else
	// create our controller and add it to mControls
	UIFactory* uiFactory = gUIMain->GetFactory();
	UISeparator* separator = uiFactory->CreateSeparator(EOrientation::Vertical); // TODO: one day this will need to serialize
	mControls.push_back(separator);

	// largely redundant, as GtkUISeparator doesn't implement ApplyLayout(), but can set size
	gUIMain->ApplyLayout(mControls);

	// set globals.mAttachParent, but tbh only as a way to get the GtkWidget we created
	// so we can add it to the current parent
	GtkWidget* containerParent = (GtkWidget*)globals.mAttachParent.mData;
	uiFactory->InitAttach(globals.mAttachParent, separator);
	GtkWidget* widget = (GtkWidget*)globals.mAttachParent.mData;
	gtk_container_add(GTK_CONTAINER(containerParent), widget);
#endif
}
#endif

//
// GridLayoutNode
//

GridLayoutNode::GridLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
}

#if 1

UIControl* GridLayoutNode::CreateRootControl()
{
	UIFactory* uiFactory = gUIMain->GetFactory();
	GtkUIFactoryState dummy;
	uiFactory->SetState(&dummy);

	return uiFactory->CreateGridContainer();
}

UIContainer::Setup* GridLayoutNode::Container_CreateSetup()
{
	return new UIGridContainer::Setup;
}

// at time of writing the only valid child is a DeviceLayoutNode
void GridLayoutNode::Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	int colIdx = mChildToColumn[childNode];
	containerSetup->AddChild(childRoot, colIdx);
}

void GridLayoutNode::Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	UIGridContainer* container = (UIGridContainer*)rootControl;

	gUIMain->GetFactory()->ContainerApply(*container, *containerSetup);
}
#else
void GridLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
#if 1
	UIFactory* uiFactory = gUIMain->GetFactory();

	// it's a bit odd, but each child doesn't have its own container, all children's controls are owned are contained by 'this' node
	UIGridContainer::Setup* setup = new UIGridContainer::Setup();

	// foreach child
#ifdef FLAT_GRID
	for(LayoutNode* cellNode : mChild)
	{
		int colIdx = mChildToColumn[cellNode];
#else
	int colIdx = 0;
	for(LayoutNode* columnNode : mChild)
	{
		for(LayoutNode* cellNode : columnNode->mChild)
		{
#endif			
			std::vector<UIControl*> controls;

			if (cellNode->CreateControls(globals, controls) == false)
				break;
				
			// each column in the .ini is actually two columns of grid; button + slider (slider is optional)
			constexpr size_t deviceColumns = 2;
			for(int x = 0; x < std::min(controls.size(), (size_t)deviceColumns); ++x)
			{
				UIControl* control = controls[x];
				GtkUIControl* native = (GtkUIControl*)control->mImpl;
				if (native->GetNeedsAdd()) // weird quirk: contained objects have already been added
					setup->AddChild(control, colIdx * deviceColumns + x);
			}
#ifdef FLAT_GRID
#else
		}

		colIdx++;
#endif		
	}

	UIGridContainer* container = uiFactory->CreateGridContainer(setup);
	mControls.push_back(container);

	// follow UINode::CreateControls(), which calls ApplyLayout() immediately after creating controls
	// LiveDevice does it in CreateUI(), which is effectively the same - ie. after the DeviceUI is created
	gUIMain->ApplyLayout(mControls);

	// backup current parent
	GtkWidget* containerParent = (GtkWidget*)globals.mAttachParent.mData;

	// get the GtkWidget from the box and update AttachParent to point to it
	uiFactory->InitAttach(globals.mAttachParent, container);

	// add newly set mAttachParent to containerParent
	GtkWidget* grid = (GtkWidget*)globals.mAttachParent.mData;
	gtk_container_add(GTK_CONTAINER(containerParent), grid);
#else
	GtkWidget* attachParent = (GtkWidget*)globals.mAttachParent.mData;
	
	GtkWidget* grid = gtk_grid_new();
	gtk_container_add(GTK_CONTAINER(attachParent), grid);

	gtk_grid_set_row_spacing(GTK_GRID(grid), 2);
	gtk_grid_set_column_spacing(GTK_GRID(grid), 2);

	// temporarily patch globals.mAttachParent to be the grid (as we're adding a level of hierarchy).
	// note that in CreateUI() through to GtkUIControl creation it will only be the prospective parent.
	// it can only be assumed actually attached in GtkUIControl::PostAttach() later.
	// possibly we could make this less weird by copy-ctor'ing globals and passing the copied one
	globals.mAttachParent.mData = grid;

	size_t numColumns = mChild.size();
	std::vector<int> row; // row number for each of the columns
	for(LayoutNode* columnNode : mChild)
		row.push_back(0);

	int colIdx = 0;
	for(LayoutNode* columnNode : mChild)
	{
		for(LayoutNode* cellNode : columnNode->mChild)
		{
			int rowIdx = row[colIdx];
			std::vector<UIControl*> controls;

			if (cellNode->CreateControls(globals, controls) == false)
				break;

			// each column in the .ini is actually two columns of grid; button + slider (slider is optional)
			constexpr size_t deviceColumns = 2;
			for(int x = 0; x < std::min(controls.size(), (size_t)deviceColumns); ++x)
			{
				UIControl* control = controls[x];
				GtkUIControl* native = (GtkUIControl*)control->mImpl;

				{
					GtkWidget* widget = native->GetWidget();

					gtk_grid_attach(GTK_GRID(grid), widget, colIdx * deviceColumns + x, rowIdx, 1, 1);
				}
			}

			row[colIdx]++;
		}

		colIdx++;
	}
#endif
}
#endif

//
// LinearLayoutNode
//

LinearLayoutNode::LinearLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
	if (const char* value = hNode->GetValue("orient"))
		if (!strcmp(value, "vertical")) // beware: this string exists elsewhere
			mOrientation = GTK_ORIENTATION_VERTICAL;
		else if (!strcmp(value, "horizontal"))
			mOrientation = GTK_ORIENTATION_HORIZONTAL;
		else
			assert(false);

	hNode->GetBool("fill", mFill);
}

#if 1
// - due to the current setup, we need to create the Setup here, as UIControl::ApplyLayout() 
//   assumes we'll add children to the mSetup which went to the UIControl ctor.
//   it doesn't actually require that the children are added to the mSetup until ApplyLayout() so we can be a bit cheeky and hold onto it
// - ultimately i hope we can separate everything to do with packing from UIControl::Setup, into a separate structure
UIControl* LinearLayoutNode::CreateRootControl()
{
	UIFactory* uiFactory = gUIMain->GetFactory();
	GtkUIFactoryState dummy;
	uiFactory->SetState(&dummy);

	return uiFactory->CreateBoxContainer(mOrientation == GTK_ORIENTATION_HORIZONTAL ? EOrientation::Horizontal : EOrientation::Vertical);
}

UIContainer::Setup* LinearLayoutNode::Container_CreateSetup()
{
	return new UIBoxContainer::Setup;
}

void LinearLayoutNode::Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	bool packExpand = false;
	bool packFill = false;
	int packPadding = 0;//5; // previously we used grid, which assumed spacing 0
	if (childNode->mPackingForParent.mFill)
		packExpand = packFill = true;

	UIBoxContainer::Setup* boxSetup = (UIBoxContainer::Setup*)setup;
	boxSetup->AddChild(childRoot, packExpand, packFill, packPadding);
}

void LinearLayoutNode::Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIBoxContainer*	boxContainer = (UIBoxContainer*)rootControl;
	UIBoxContainer::Setup* boxSetup = (UIBoxContainer::Setup*)setup;

	gUIMain->GetFactory()->ContainerApply(*boxContainer, *boxSetup);
}

#else
void LinearLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
#if 1
	UIFactory* uiFactory = gUIMain->GetFactory();

	// it's a bit odd, but each child doesn't have its own container, all children's controls are owned are contained by 'this' node
	UIBoxContainer::Setup* setup = new UIBoxContainer::Setup(mOrientation == GTK_ORIENTATION_HORIZONTAL ? EOrientation::Horizontal : EOrientation::Vertical);

	// foreach child
	for(LayoutNode* child : mChild)
	{
		// gather the controls 
		// note that UINode's CreateControls() implementation will add UIControls it creates to its own mControls[] via its SetControlCreatedHandler call
		std::vector<UIControl*> childControls;
		bool shouldFillParent = false;

		if (child->CreateControls(globals, childControls) == false)
			break;

		// add all of those controls to globals.mAttachParent, with the specified padding (applied to all)
		bool packExpand = false;
		bool packFill = false;
		int packPadding = 0;//5; // previously we used grid, which assumed spacing 0
		
		for(UIControl* control : childControls) // where has the GetNeedsAdd() logic gone. do we need it here
		{
			// things like Chooser have complex composition (ie. have their own nested containers), in this case they already have a parent assigned
			// so we should not attempt to parent them to our this container
			GtkUIControl* native = (GtkUIControl*)control->mImpl;
			if (native->GetNeedsAdd()) // weird quirk: contained objects have already been added
				setup->AddChild(control, packExpand, packFill, packPadding);
		}
	}

	UIBoxContainer* container = uiFactory->CreateBoxContainer(setup);
	mControls.push_back(container);

	// follow UINode::CreateControls(), which calls ApplyLayout() immediately after creating controls
	// LiveDevice does it in CreateUI(), which is effectively the same - ie. after the DeviceUI is created
	gUIMain->ApplyLayout(mControls);

	// backup current parent
	GtkWidget* containerParent = (GtkWidget*)globals.mAttachParent.mData;

	// get the GtkWidget from the box and update AttachParent to point to it
	uiFactory->InitAttach(globals.mAttachParent, container);

	// add newly set mAttachParent to containerParent
	// fix for box's container_add doesn't auto-fill
	GtkWidget* box = (GtkWidget*)globals.mAttachParent.mData;
	if (GTK_IS_BOX(containerParent))
		gtk_box_pack_start(GTK_BOX(containerParent), box, mFill, mFill, 0);
	else
		gtk_container_add(GTK_CONTAINER(containerParent), box);
#else
	GtkWidget* attachParent = (GtkWidget*)globals.mAttachParent.mData;
	GtkWidget* box = gtk_box_new(mOrientation, 0);

	// fix for box's container_add doesn't auto-fill
	if (GTK_IS_BOX(attachParent))
		gtk_box_pack_start(GTK_BOX(attachParent), box, mFill, mFill, 0);
	else
		gtk_container_add(GTK_CONTAINER(attachParent), box);

	// patch parent, see comment in GridLayout::PopulateNodeCustom()
	globals.mAttachParent.mData = box;

	// foreach child
	for(LayoutNode* child : mChild)
	{
		// gather the controls 
		std::vector<UIControl*> controls;
		bool shouldFillParent = false;

		if (child->CreateControls(globals, controls) == false)
			break;

		bool packExpand = false;
		bool packFill = false;
		int packPadding = 0;//5; // previously we used grid, which assumed spacing 0
		if (shouldFillParent)
		{
			packExpand = true;
			packFill = true;
			packPadding = 0;
		}

		// add all of those controls (except the ones already contained) to globals.mAttachParent, with the specified padding (applied to all)
		for(UIControl* control : controls)
		{
			GtkUIControl* native = (GtkUIControl*)control->mImpl;

			if (native->GetNeedsAdd()) // weird quirk: contained objects have already been added
			{
				GtkWidget* widget = native->GetWidget();
				GtkWidget* oldParent = gtk_widget_get_parent(widget);

				gtk_box_pack_start(GTK_BOX(globals.mAttachParent.mData), widget, packExpand, packFill, packPadding);
			}
		}
	}
#endif
}
#endif

//
// DeviceLayoutNode
//

int DeviceLayoutNode::gBadID = 0;

DeviceLayoutNode::DeviceLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
	if (Device* device = CreateDevice(hNode, init.mRefresh))
	{
		std::string path = hNode->GetFullPath() + "=" + device->mIniID;

		mDevice = device;

		int badID = gBadID++;
		printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
		device->mIDInt = badID;
		
		mLiveDevice = LiveDevice::Static_AddUninitDevice(
			device, 
			std::string(device->mName.mText),
			path);
		assert(mLiveDevice);
	}
}

bool DeviceLayoutNode::IsValid() const
{
	return mDevice && mLiveDevice;
}

// cloned from same UINode method. see there as we inherit all its issues
UIControl* DeviceLayoutNode::CreateRootControl()
{
	GtkUIFactoryState dummy;
	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->SetState(&dummy);

	return uiFactory->CreateBoxContainer(EOrientation::Horizontal);
}

bool DeviceLayoutNode::CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls)
{
	bool shouldFillParent;
	mLiveDevice->CreateUI(&globals, outControls, shouldFillParent);
	mPackingForParent.mFill = shouldFillParent;

	// clunky dupe of code in LinearLayoutNode::Container_AddChild()
	bool packExpand = false;
	bool packFill = false;
	int packPadding = 0;//5; // previously we used grid, which assumed spacing 0
	if (shouldFillParent)
		packExpand = packFill = true;

	// since we're not a container type (we don't implement Container_CreateSetup()), 
	// it actually doesn't matter what we return here anyway

	// but we do still need to make sure that
	// - outControls[] are all added as children of the root
	UIBoxContainer::Setup setup;
	for(UIControl* control : outControls)
	{
		GtkUIControl* native = (GtkUIControl*)control->mImpl;
		if (native->GetNeedsAdd())
			setup.AddChild(control, packExpand, packFill, packPadding);
	}
	// - we call ApplyLayout() on the root
	std::vector<UIControl*> rootControls;
	assert(mControls.size() == 1); // since DeviceUI maintains its own controls array, this should just contain the root control
	rootControls.push_back(mControls[0]);
	gUIMain->ApplyLayout(rootControls);

	// apply container packing
	UIBoxContainer* boxContainer = (UIBoxContainer*)mControls[0];
	gUIMain->GetFactory()->ContainerApply(*boxContainer, setup);

	return true;
}

void DeviceLayoutNode::PostAttach()
{
	mLiveDevice->PostAttach();
}

void Layout_UIInit(UIMain* uiMain)
{
	gUIMain = uiMain;
	UINode::Static_SetUIMain(uiMain);
}
