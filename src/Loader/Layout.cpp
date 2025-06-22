/*
 * Original goal was just to make it quick to add pages and components to those pages.
 * Now aiming at more control over layout on individual pages and to generally 
 * improve the loading process (e.g. so gutter and pager require less custom flow).
 * 
 * The outer levels of the layout tend to contain grouping, while the inner parts
 * describe 'Device's to create, which merely consume their child data as inputs
 * rather than being literal control definitions we get in the outer parts.
 */

#include "Loader/Layout.h"
#include "Loader/Main.h"
#include "Device/Live/LiveDevice.h"
#include "Device/BaseClasses/Device.h"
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

static void LayoutLoad_UINode(const HNode* hNode, UINode* lNode, const LayoutNode::InitData& init)
{
}

void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init)
{
	gRoot = lNode;

	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "stack")
			StackLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<StackLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "grid")
			GridLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LinearLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "separator")
			SeparatorLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<SeparatorLayoutNode>(hNodeChild, init), init);
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

//
//
//

LayoutNode::LayoutNode(const HNode* hNode, const InitData& init)
{
	if (hNode)
	{
		mName = hNode->mName;
		mID = hNode->mID; // for debugging

		// initial crude packing information
		// - existing yaml spec is that a node specifies packing for its parent
		// - this previously only worked on LinearLayoutNode
		// - roll it out so all nodes can have a 'fill'
		// - while it seems a bit confusing for the child of a Linear to have the packing struct of the Linear
		//   it is at least logical
		// - however, this seriously restricts our ability to represent packing information in a child
		//   because (at time of writing) the HNode is no longer available by the point we're applying packing
		//   so for now just keep it very simple: a flag
		hNode->GetBool("fill", mPackingForParent.mFill);
	}
}

LayoutNode::~LayoutNode()
{
	for (LayoutNode* child : mChildNodes)
		delete child;
}

//
// Populate LayoutNodes (with gtk widgets etc)
//

UIControl* Layout_Populate(UIMain* uiMain)
{
	return gRoot->VisitNodeAndCreateRoot(uiMain, true);
}

UIControl* LayoutNode::VisitNodeAndCreateRoot(UIMain* uiMain, bool isRoot)
{
	// create this nodes root
	// - it may be the only UIControl we have
	// - or it may be a UIContainer for the other controls
	UIControl* rootControl = CreateRootControl(uiMain);
	rootControl->mDebugName = mName;
	mControls.push_back(rootControl);
	//printf("%p setting name %s\n", rootControl->mImpl, mName.c_str());

	// use the legacy function to create the supplemental controls
	// they add to mControls[], as before
	std::vector<UIControl*> supplementalControls;
	CreateControls(uiMain, supplementalControls); // note: this also has a return value

	// now we need to recurse to child nodes
	if (UIContainer::Setup* setup = Container_CreateSetup(uiMain))
	{
		for(UIControl* control : supplementalControls)
			Container_AddChild(uiMain, setup, nullptr, control); // we don't have a LayoutNode. at best we could pass 'this'

		for(LayoutNode* childNode : mChildNodes)
		{
			UIControl* childRoot = childNode->VisitNodeAndCreateRoot(uiMain, false);
			// this is a virtual function
			// - it takes childNode so we can read the packing (assuming LayoutNode can keep its HNode)
			// - it does <something> with childRoot, generally its going to build a Packing
			Container_AddChild(uiMain, setup, childNode, childRoot);
		}

		Container_AttachChildNodes(uiMain, (UIContainer*)rootControl, setup);
		delete setup;

		// all the container fill logic has moved to GtkUI*Container::ContainerApply()
		// but that means nothing is calling GtkUIControl::ApplyLayout() on them

		#if 0
		printf("%p applying name %s\n", rootControl->mImpl, mName.c_str());
		uiMain->ApplyLayout(mControls);
		#else // we do miss some nodes this way, but it ensures that names overridden in Container_AddChild() are applied
		for(LayoutNode* childNode : mChildNodes)
		{
			UIControl* childRoot = childNode->mControls[0];

			switch(childNode->Layout_GetType())
			{
			case StackLayoutNode::Layout_NodeType:
			case GridLayoutNode::Layout_NodeType:
			case LinearLayoutNode::Layout_NodeType:
				//printf("%p applying name %s\n", childRoot->mImpl, childRoot->mDebugName.c_str());
				uiMain->ApplyLayout(childNode->mControls);
				break;
			}
		}
		#endif
	}

	// i'm not supre sure this is the right order, but i think it's roughly consistent with what went before
	PostAttach();

	return rootControl;
}

void Layout_Free()
{
	delete gRoot;
}

//
// StackLayoutNode
//

void StackLayoutNode::Static_LayoutLoad(const HNode* hNode, StackLayoutNode* lNode, const LayoutNode::InitData& init)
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
			GridLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LinearLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else
			LayoutLoad_Fail(hNode);
	}
}

StackLayoutNode::StackLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
	mPackingForParent.mFill = true;
}

UIControl* StackLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateStackContainer();
}

UIContainer::Setup* StackLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	UIStackContainer::Setup* setup = new UIStackContainer::Setup;

	for(const PageData& pageData : mPageData)
		setup->AddPage(pageData.mPageName, pageData.mPageIcon);

	return setup;
}

void StackLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIStackContainer::Setup* containerSetup = (UIStackContainer::Setup*)setup;

	// we don't have a child *index* and the child date is stored in a vector, not a map
	// so just search to find the page index of the given child
	size_t searchIndex = 0;
	for(LayoutNode* searchChild : mChildNodes)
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

void StackLayoutNode::Container_AttachChildNodes(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIStackContainer::Setup* containerSetup = (UIStackContainer::Setup*)setup;
	UIStackContainer* container = (UIStackContainer*)rootControl;

	uiMain->GetFactory()->ContainerApply(*container, *containerSetup);
}

//
// SeparatorLayoutNode
//

void SeparatorLayoutNode::Static_LayoutLoad(const HNode* hNode, SeparatorLayoutNode* lNode, const LayoutNode::InitData& init)
{
}

UIControl* SeparatorLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateSeparator(EOrientation::Vertical); // TODO: one day this will need to serialize (or have knowledge of its parent and infer)
}

//
// GridLayoutNode
//

void GridLayoutNode::Static_LayoutLoad(const HNode* hNode, GridLayoutNode* lNode, const LayoutNode::InitData& init)
{
	int columnIndex = 0;
	for(const HNode* hNodeColumn : hNode->mChildren)
	{
		assert(hNodeColumn->mName == "col");
		for(const HNode* hNodeCell : hNodeColumn->mChildren)
		{
			//assert(hNodeColumn->mName == "whatever device uses"); << it's too varied to know
			DeviceLayoutNode* deviceLayoutNode = lNode->CreateChild<DeviceLayoutNode>(hNodeCell, init);
			DeviceLayoutNode::Static_LayoutLoad(hNodeCell, deviceLayoutNode, init);
			lNode->mChildToColumn.emplace(deviceLayoutNode, columnIndex);
		}
		++columnIndex;
	}
}

GridLayoutNode::GridLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
}

UIControl* GridLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateGridContainer();
}

UIContainer::Setup* GridLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIGridContainer::Setup;
}

// at time of writing the only valid child is a DeviceLayoutNode
void GridLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	int colIdx = mChildToColumn[childNode];
	containerSetup->AddChild(childRoot, colIdx);
}

void GridLayoutNode::Container_AttachChildNodes(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIGridContainer::Setup* containerSetup = (UIGridContainer::Setup*)setup;
	UIGridContainer* container = (UIGridContainer*)rootControl;

	uiMain->GetFactory()->ContainerApply(*container, *containerSetup);
}

//
// LinearLayoutNode
//

void LinearLayoutNode::Static_LayoutLoad(const HNode* hNode, LinearLayoutNode* lNode, const LayoutNode::InitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "grid")
			GridLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else if (UINode::Static_IsValid(hNodeChild, lNode, init))
			LayoutLoad_UINode(hNodeChild, UINode::Static_CreateChildFrom(hNodeChild, lNode, init), init);
		else
			DeviceLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<DeviceLayoutNode>(hNodeChild, init), init);
	}
}

LinearLayoutNode::LinearLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
	if (const char* value = hNode->GetValue("orient"))
		if (!strcmp(value, "vertical")) // beware: this string exists elsewhere
			mOrientation = EOrientation::Vertical;
		else if (!strcmp(value, "horizontal"))
			mOrientation = EOrientation::Horizontal;
		else
			assert(false);

	hNode->GetBool("fill", mFill);
}

// - due to the current setup, we need to create the Setup here, as UIControl::ApplyLayout() 
//   assumes we'll add children to the mSetup which went to the UIControl ctor.
//   it doesn't actually require that the children are added to the mSetup until ApplyLayout() so we can be a bit cheeky and hold onto it
// - ultimately i hope we can separate everything to do with packing from UIControl::Setup, into a separate structure
UIControl* LinearLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateBoxContainer(mOrientation);
}

UIContainer::Setup* LinearLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIBoxContainer::Setup;
}

void LinearLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	bool packExpand = false;
	bool packFill = false;
	int packPadding = 0;//5; // previously we used grid, which assumed spacing 0
	if (childNode->mPackingForParent.mFill)
		packExpand = packFill = true;

	UIBoxContainer::Setup* boxSetup = (UIBoxContainer::Setup*)setup;
	boxSetup->AddChild(childRoot, packExpand, packFill, packPadding);
}

void LinearLayoutNode::Container_AttachChildNodes(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIBoxContainer*	boxContainer = (UIBoxContainer*)rootControl;
	UIBoxContainer::Setup* boxSetup = (UIBoxContainer::Setup*)setup;

	uiMain->GetFactory()->ContainerApply(*boxContainer, *boxSetup);
}

//
// DeviceLayoutNode
//

int DeviceLayoutNode::gBadID = 0;

void DeviceLayoutNode::Static_LayoutLoad(const HNode* hNode, DeviceLayoutNode* lNode, const LayoutNode::InitData& init)
{
	if (lNode)
		;
	else
		LayoutLoad_Fail(hNode);
}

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
UIControl* DeviceLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateBoxContainer(EOrientation::Horizontal);
}

bool DeviceLayoutNode::CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls)
{
	bool shouldFillParent;
	mLiveDevice->CreateUI(outControls, shouldFillParent);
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
		if (uiMain->ControlNeedsContainerAdd(control))
			setup.AddChild(control, packExpand, packFill, packPadding);
	// - we call ApplyLayout() on the root
	std::vector<UIControl*> rootControls;
	assert(mControls.size() == 1); // since DeviceUI maintains its own controls array, this should just contain the root control
	rootControls.push_back(mControls[0]);
	uiMain->ApplyLayout(rootControls);

	// apply container packing
	UIBoxContainer* boxContainer = (UIBoxContainer*)mControls[0];
	uiMain->GetFactory()->ContainerApply(*boxContainer, setup);

	return true;
}

void DeviceLayoutNode::PostAttach()
{
	mLiveDevice->PostAttach();
}

void Layout_UIInit(UIMain* uiMain)
{
	UINode::Static_SetUIMain(uiMain);
}
