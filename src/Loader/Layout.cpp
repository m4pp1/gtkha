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

#if 0
static void LayoutLoad_Control(const HNode* hNode, ControlLayoutNode* lNode, const LayoutNode::InitData& init)
{
}
#else
static void LayoutLoad_UINode(const HNode* hNode, UINodeLayoutNode* lNode, const LayoutNode::InitData& init)
{

}
#endif

static void LayoutLoad_Linear(const HNode* hNode, LinearLayoutNode* lNode, const LayoutNode::InitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "grid")
			LayoutLoad_Grid(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LayoutLoad_Linear(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		#if 0			
		else if (ControlLayoutNode::Static_IsValid(hNodeChild))
			LayoutLoad_Control(hNodeChild, lNode->CreateChild<ControlLayoutNode>(hNodeChild, init), init);
		#else
		else if (UINodeLayoutNode::Static_IsValid(hNodeChild))
			LayoutLoad_UINode(hNodeChild, lNode->CreateChild<UINodeLayoutNode>(hNodeChild, init), init);
		#endif
		else
			LayoutLoad_Device(hNodeChild, lNode->CreateChild<DeviceLayoutNode>(hNodeChild, init), init);
	}
}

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
	gRoot->PopulateRecursive(parent, provider);
}

void LayoutNode::PopulateRecursive(GtkWidget* parent, GtkCssProvider* provider)
{
	GtkUIFactoryState globals;
	globals.mAttachParent = parent;
	globals.mProvider = provider;
	// globals.mCallbackParam will be set later

	// give the node the opportunity to specify a custom parent
	// (there are some definite quirks here, along with inconsistencies about globals.mAttachParent)
	GtkWidget* container = PopulateNodeCustom(globals);

	for(LayoutNode* child : mChild)
		if (child->GetType() == DeviceLayoutNode::NodeType)
		{
			DeviceLayoutNode* deviceNode = (DeviceLayoutNode*)child;
			deviceNode->mLiveDevice->PostAttach();
		}
		#if 0
		else if (child->GetType() == ControlLayoutNode::NodeType)
		{
			ControlLayoutNode* controlNode = (ControlLayoutNode*)child;
			controlNode->PostAttach();
		}
		#else
		else if (child->GetType() == UINodeLayoutNode::NodeType)
		{
			((UINodeLayoutNode*)child)->PostAttach();
		}
		#endif

	for(LayoutNode* child : mChild)
	{
		GtkWidget* childParent = container ? container : parent;
		if (GtkWidget* customParent = PopulateNodePreChildCustom(child))
			childParent = customParent;

		child->PopulateRecursive(childParent, provider);
	}
}

void Layout_Free()
{
	delete gRoot;
}

//
// StackLayoutNode
//

StackLayoutNode::StackLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
}

StackLayoutNode::~StackLayoutNode()
{
	delete mSidebar;
}

GtkWidget* StackLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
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
		gtk_box_pack_start(GTK_BOX(globals.mAttachParent), hbox, true, true, 0);
	}

	return mStack;
}

// for each child of the stack (a page), create a custom container to attach to the stack
GtkWidget* StackLayoutNode::PopulateNodePreChildCustom(LayoutNode* child)
{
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

	return vbox;
}

//
// SeparatorLayoutNode
//

GtkWidget* SeparatorLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
	GtkWidget* separator = gtk_separator_new(GTK_ORIENTATION_VERTICAL); // TODO: one day this will need to serialize
	gtk_box_pack_start(GTK_BOX(globals.mAttachParent), separator, false, false, 2);

	return separator;
}

//
// GridLayoutNode
//

GridLayoutNode::GridLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
}

GtkWidget* GridLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
	GtkWidget* grid = gtk_grid_new();
	gtk_container_add(GTK_CONTAINER(globals.mAttachParent), grid);

	gtk_grid_set_row_spacing(GTK_GRID(grid), 2);
	gtk_grid_set_column_spacing(GTK_GRID(grid), 2);

	// temporarily patch globals.mAttachParent to be the grid (as we're adding a level of hierarchy).
	// note that in CreateUI() through to GtkUIControl creation it will only be the prospective parent.
	// it can only be assumed actually attached in GtkUIControl::PostAttach() later.
	// possibly we could make this less weird by copy-ctor'ing globals and passing the copied one
	GtkWidget* oldParent = globals.mAttachParent;
	globals.mAttachParent = grid;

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

			if (cellNode->GetType() == DeviceLayoutNode::NodeType)
			{
				DeviceLayoutNode* deviceNode = (DeviceLayoutNode*)cellNode;

				bool dummy;
				deviceNode->mLiveDevice->CreateUI(&globals, controls, dummy);
			}
			#if 0
			else if (cellNode->GetType() == ControlLayoutNode::NodeType)
			{
				((ControlLayoutNode*)cellNode)->CreateUI(controls);
			}
			#else
			else if (cellNode->GetType() == UINodeLayoutNode::NodeType)
			{
				((UINodeLayoutNode*)cellNode)->CreateControls(&globals, controls);
			}
			#endif
			else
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

	globals.mAttachParent = oldParent;

	return grid;
}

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

GtkWidget* LinearLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
	GtkWidget* box = gtk_box_new(mOrientation, 0);

	// fix for box's container_add doesn't auto-fill
	if (GTK_IS_BOX(globals.mAttachParent))
		gtk_box_pack_start(GTK_BOX(globals.mAttachParent), box, mFill, mFill, 0);
	else
		gtk_container_add(GTK_CONTAINER(globals.mAttachParent), box);

	// patch parent, see comment in GridLayout::PopulateNodeCustom()
	GtkWidget* oldParent = globals.mAttachParent;
	globals.mAttachParent = box;

	for(LayoutNode* child : mChild)
	{
		std::vector<UIControl*> controls;
		bool shouldFillParent = false;

		if (child->GetType() == DeviceLayoutNode::NodeType)
		{
			DeviceLayoutNode* device = (DeviceLayoutNode*)child;

			device->mLiveDevice->CreateUI(&globals, controls, shouldFillParent);
		}
		#if 0
		else if (child->GetType() == ControlLayoutNode::NodeType)
		{
			((ControlLayoutNode*)child)->CreateUI(controls);
		}
		#else
		else if (child->GetType() == UINodeLayoutNode::NodeType)
		{
			// nothing sets shouldFillParent yet
			((UINodeLayoutNode*)child)->CreateControls(&globals, controls);
		}
		#endif
		else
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

		for(UIControl* control : controls)
		{
			GtkUIControl* native = (GtkUIControl*)control->mImpl;

			if (native->GetNeedsAdd()) // weird quirk: contained objects have already been added
			{
				GtkWidget* widget = native->GetWidget();

				gtk_box_pack_start(GTK_BOX(globals.mAttachParent), widget, packExpand, packFill, packPadding);
			}
		}
	}

	globals.mAttachParent = oldParent;

	return box;
}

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

#if 0
//
// Control (we're aiming for something like LiveDevice)
//

std::vector<ControlLayoutNode::Control*> ControlLayoutNode::gControls;
UIMain* ControlLayoutNode::gUIMain;

void ControlLayoutNode::Static_Init(UIMain* uiMain)
{
	gUIMain = uiMain;
}

const bool ControlLayoutNode::Static_IsValid(const HNode* hNode)
{
	if (UIControl* dummy = Static_CreateControlFromName(hNode->mName, nullptr))
	{
		delete dummy;
		return true;
	}

	return false;
}

UIControl* ControlLayoutNode::Static_CreateControlFromName(const std::string& name, UIFactory* uiFactory)
{
	// TODO: probably some way of storing names in the types
	// also we probably want to support types with more than one control, so this would be something like CreateControls(std::vector<UIControl*>& outControls)
	if (name == "uilabel")
		return uiFactory ? uiFactory->CreateLabel() : new UILabel;
	else if (name == "uibutton")
		return uiFactory ? uiFactory->CreateButton() : new UIButton;
	else if (name == "uitogglebutton")
		return uiFactory ? uiFactory->CreateToggleButton() : new UIToggleButton;

	return nullptr;
}

void ControlLayoutNode::Static_ControlCallback(void* param, UIControl* control)
{
	ControlLayoutNode* node = (ControlLayoutNode*)param;
	node->ControlCallback(param, control);
}

void ControlLayoutNode::ControlCallback(void* param, UIControl* control)
{
	// void LiveDevice::ProcessEvent(UIControl* control) ->
	// LiveDevice::CopyNativeToUIControl()
	gUIMain->CopyNativeToUIControl(mControl.mUIControls);

	// try and do something with the output
	const PropertyData* data = control->GetEventProperty();
	assert(data);
	const PropertyDef* def = control->GetPropDefFor(data);
	assert(def);
	switch(def->mType)
	{
	case PropertyType::Bool:
		{
			const BoolPropertyData* boolData = (const BoolPropertyData*)data;
			printf("state=%d\n", boolData->Get());
		}
		break;
	default:
		assert(false);
	}
}

static bool IsInterestingProperty(const PropertyDef& def)
{
	// TODO: maybe something with def.mFlags instead

	if (!strcmp(def.mName, "label"))
		return true;

	return false;
}

ControlLayoutNode::ControlLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
	const std::string& name = hNode->mName;
	gControls.push_back(&mControl);

	// create a dummy to get reflection data from
	UIControl* dummy = Static_CreateControlFromName(hNode->mName, nullptr);
	assert(dummy);
	mControlTypes.push_back(hNode->mName.c_str());

	// create a dynamic set of properties we need to retain
	// - generally this is stuff we need to serialize/maintain
	const Reflectable::Data& reflectData = dummy->GetReflectionData();
	int offset = sizeof(Control::MyReflectable);
	for(const PropertyDef& def : reflectData.mDefs)
	{
		if (IsInterestingProperty(def))
		{
			mControl.mReflectDefs.mDefs.push_back(PropertyDef(def.mName, def.mType, offset));
			mControl.mReflectSrcDefs.push_back(&def);

			offset += PropertyData_GetSize(def.mType);
		}
	}

	// allocate storage
	unsigned char* buffer = new unsigned char[offset];
	// clear data section
	int dataBase = sizeof(Control::MyReflectable);
	int dataSize = offset - dataBase;
	memset(buffer + dataBase, 0, dataSize);
	// initialize struct (members, set vtable etc)
	mControl.mData = (Control::MyReflectable*)buffer;
	new (mControl.mData) Control::MyReflectable();
	mControl.mData->mDefs = &mControl.mReflectDefs;

	// populate from HNode
	for(const PropertyDef& def : mControl.mReflectDefs.mDefs)
	{
		PropertyData* data = mControl.mData->GetPropDataFor(def);

		switch(def.mType)
		{
		case PropertyType::FixedString:
			{
				FixedStringPropertyData* stringData = (FixedStringPropertyData*)data;
				if (const char* value = hNode->GetValue(def.mName))
					stringData->Set(value, false);
			}
			break;
		default:
			assert(false);
		}
	}

	// delete the temporary
	delete dummy;
}

ControlLayoutNode::~ControlLayoutNode()
{
	std::vector<Control*>::iterator iter = std::find(gControls.begin(), gControls.end(), &mControl);
	assert(iter != gControls.end());
	gControls.erase(iter);
}

GtkWidget* ControlLayoutNode::PopulateNodeCustom(GtkUIFactoryState& globals)
{
	// afaics unless we're a container, we don't need to implement anything
	return nullptr;
}

void ControlLayoutNode::CreateUI(std::vector<UIControl*>& outControls)
{
	// GridLayoutNode::PopulateNodeCustom() would call 
	// LiveDevice::CreateUI() which does these things...

	// create the underlying UIControl
	UIFactory::State state;
	state.mCallbackFunction = Static_ControlCallback;
	state.mCallbackParam = this;//&mControl;

	UIFactory* uiFactory = gUIMain->GetFactory();
	uiFactory->SetState(&state);

	// create controls
	std::string type = FourCC(mControl.mData->GetType());
	for(const std::string& controlType : mControlTypes)
	{
		// we specify a factory and use the actual platform CreateLabel() instead here
		#if 0
		UILabel* control = (UILabel*)Static_CreateControlFromName(controlType, uiFactory);
		
		control->mLabel.Set("hello!");
		control->mSizeX = 100;
		#else
		UIControl* control = Static_CreateControlFromName(controlType, uiFactory);
		#endif

		// lazily assume all our defs are for this control (we could have another parallel array, per mReflectSrcDefs[])
		int index = 0;
		for(const PropertyDef& srcDef : mControl.mReflectDefs.mDefs)
		{
			PropertyData* srcData = mControl.mData->GetPropDataFor(srcDef);
			
			const PropertyDef* dstDef = mControl.mReflectSrcDefs[index];
			PropertyData* dstData = control->GetPropDataFor(*dstDef);

			#if 0
			PropertyData_Copy(srcDef.mType, srcData, dstData, false);
			#else
			const Reflectable::Data& data = mControl.mData->GetReflectionData();
			PropertyBinding::Bind(mControl.mData, srcData, control, dstData, true);
			#endif

			++index;
		}
	
		mControl.mUIControls.push_back(control);
	}

	// apply layout
	gUIMain->ApplyLayout(mControl.mUIControls);

	// Write UIState to native controls
	//CopyUIControlToNative()		
	gUIMain->CopyUIControlToNative(mControl.mUIControls);

	// copy to output array for packing into parent
	for(UIControl* control : mControl.mUIControls)
		outControls.push_back(control);
}

// blindly following the convention of LayoutNode::PopulateRecursive()
// which calls LiveDevice::PostAttach()
void ControlLayoutNode::PostAttach()
{
	gUIMain->PostAttach(mControl.mUIControls);
}
#else
UIMain* UINodeLayoutNode::gUIMain;

void UINodeLayoutNode::Static_Init(UIMain* uiMain)
{
	gUIMain = uiMain;
	UINode::Static_SetUIMain(uiMain);
}

const bool UINodeLayoutNode::Static_IsValid(const HNode* hNode)
{
	if (UINode* dummy = CreateUINode(*hNode))
	{
		delete dummy;
		return true;
	}

	return false;
}

UINodeLayoutNode::UINodeLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
	, mUINode(CreateUINode(*hNode))
{
	mUINode->RegisterForRefresh(init.mRefresh);
}

UINodeLayoutNode::~UINodeLayoutNode()
{
	delete mUINode;
}

void UINodeLayoutNode::CreateControls(UIFactory::State* globals, std::vector<UIControl*>& outControls) const
{
	UINode_CreateControls(mUINode, globals);

	for(UIControl* control : mUINode->mControls)
		outControls.push_back(control);

	// hacky update call, should be <somewhere else>
	// - UINode properties -> UIControl properties
	mUINode->Main_Update();
	// - ?
	gUIMain->ApplyLayout(mUINode->mControls);
	// - UIControl properties -> GTK
	gUIMain->CopyUIControlToNative(mUINode->mControls);
}

void UINodeLayoutNode::PostAttach()
{
	gUIMain->PostAttach(mUINode->mControls);
}
#endif

