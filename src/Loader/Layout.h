#pragma once
#include "common.h"
#include <gtk/gtk.h>
#include "UI/GTK/GTKUIFactory.h"
#include "Util/Config/HNode.h"

class  Device;
class  LiveDevice;
class  RefreshHandler;
struct Sidebar;

#define FLAT_GRID

struct LayoutNode
{
	struct InitData
	{
		InitData(RefreshHandler& refresh)
			: mRefresh(refresh)
		{
		}
	
		RefreshHandler& mRefresh;
	};
	
	LayoutNode(const HNode* hNode, const InitData& init)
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
	virtual ~LayoutNode()
	{
		for (LayoutNode* child : mChild)
			delete child;
	}

	template<typename T=LayoutNode>
	T* CreateChild(const HNode* hNodeChild, const InitData& init)
	{
		T* lNodeChild = new T(hNodeChild, init);
		if (lNodeChild->IsValid())
		{
			mChild.push_back(lNodeChild);
			return lNodeChild;
		}
		else
		{
			delete lNodeChild;
			return nullptr;
		}
	}

	void PopulateRecursive(UIAttach& parent, GtkCssProvider* provider);

	static constexpr int Layout_NodeType = 'NODE';
	virtual int Layout_GetType() const { return Layout_NodeType; }

	virtual bool IsValid() const { return true; }

	// once our entire LayoutNode hierachy has been created (ie. all mChild[]),
	// recursively call this, to create and attach controls
	UIControl* VisitNodeAndCreateRoot(UIAttach& parent, GtkCssProvider* provider, bool isRoot);

	// things we call on the parent
	//virtual void PopulateNodeCustom(GtkUIFactoryState& globals) { } // may change globals.mAttachParent
	//virtual void PopulateNodePreChildCustom(LayoutNode* child, UIAttach& attach) { } // may change attach
	// things a parent calls on its child nodes

	// create the main control
	// - all layout nodes need a root control
	// - containers only care about root controls (ie. replaces some of the UIControl::GetNeedsAdd() logic)
	virtual UIControl* CreateRootControl() = 0;
	// UINode/UIDeviceNodes are slightly different: 
	// - their contents is not created from LayoutNodes
	// - they do still have a single RootControl (eg. a frame/hbox)
	// - but all their other controls can be conisdered supplemental (and are parented to the root)
	virtual bool CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls) { return false; } // TODO: should take baseclass UIFactory::State instead of derived GtkUIFactoryState
	// containers are a bit fiddly to setup currently, as there aren't concrete types we can easily create on the stack
	// so we instead add these virtuals to handle this
	// only container types need implement these functions
	virtual UIContainer::Setup* Container_CreateSetup() { return nullptr; }
	virtual void Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) {}
	virtual void Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup) {}

	virtual void PostAttach() {}

	std::string mName;
	std::string mID;
	struct PackingForParent
	{
		bool mFill = false;
	} mPackingForParent;

	std::vector<LayoutNode*> mChild; // rename to mChildNodes[]?
	std::vector<UIControl*> mControls;
};

struct StackLayoutNode : LayoutNode
{
	StackLayoutNode(const HNode* hNode, const InitData& init);
	~StackLayoutNode();

	static constexpr int Layout_NodeType = 'STAK';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	//virtual void PopulateNodeCustom(GtkUIFactoryState& globals) override;
	//virtual void PopulateNodePreChildCustom(LayoutNode* child, UIAttach& attach) override;
	virtual UIControl* CreateRootControl() override;
	virtual UIContainer::Setup* Container_CreateSetup() override;
	virtual void Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup) override;
	
	struct PageData
	{
		std::string mPageName;
		std::string mPageIcon;
	};
	std::vector<PageData> mPageData;

	Sidebar* mSidebar = nullptr;
	GtkWidget* mStack = nullptr;
};

struct SeparatorLayoutNode : LayoutNode
{
	SeparatorLayoutNode(const HNode* hNode, const InitData& init) : LayoutNode(hNode, init) {}

	static constexpr int Layout_NodeType = 'SEPA';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	//virtual void PopulateNodeCustom(GtkUIFactoryState& globals) override;
	virtual UIControl* CreateRootControl() override { return nullptr; }
};

struct GridLayoutNode : LayoutNode
{
	GridLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int Layout_NodeType = 'GRID';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	//virtual void PopulateNodeCustom(GtkUIFactoryState& globals) override;
	virtual UIControl* CreateRootControl() override;
	virtual UIContainer::Setup* Container_CreateSetup() override;
	virtual void Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup) override;

#ifdef FLAT_GRID
	std::map<LayoutNode*, int> mChildToColumn;
#endif
};

#ifdef FLAT_GRID
#else
struct GridColumnLayoutNode : LayoutNode
{
	GridColumnLayoutNode(const HNode* hNode, const InitData& init) : LayoutNode(hNode, init) {}

	static constexpr int Layout_NodeType = 'GCOL';
	virtual int Layout_GetType() const override { return Layout_NodeType; }
};
#endif

struct LinearLayoutNode : LayoutNode
{
	LinearLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int Layout_NodeType = 'LINE';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	//virtual void PopulateNodeCustom(GtkUIFactoryState& globals) override;
	virtual UIControl* CreateRootControl() override;
	virtual UIContainer::Setup* Container_CreateSetup() override;
	virtual void Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup) override;

	GtkOrientation mOrientation = GTK_ORIENTATION_VERTICAL;
	bool mFill = true;
};

struct DeviceLayoutNode : LayoutNode
{
	DeviceLayoutNode(const HNode* hNode, const InitData& init);

	virtual bool IsValid() const override;
	virtual UIControl* CreateRootControl() override;
	virtual bool CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls) override;
	virtual void PostAttach() override;

	static constexpr int Layout_NodeType = 'DEVI';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	Device* mDevice = nullptr;
	//UIBoxContainer::Setup* mBoxSetup = nullptr;
	LiveDevice* mLiveDevice = nullptr;
	static int gBadID;
};

class UIMain;

void Layout_UIInit(UIMain* uiMain); // replaces direct call to UINodeLayoutNode::Static_Init()
void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init);
void Layout_Populate(GtkWidget* parent, GtkCssProvider* provider);
void Layout_Free();
