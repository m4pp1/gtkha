#pragma once
#include "common.h"
#include "UI/UIControl.h"
#include "Util/Config/HNode.h"

class  Device;
class  LiveDevice;
class  RefreshHandler;

class LayoutNode
{
public:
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
		for (LayoutNode* child : mChildNodes)
			delete child;
	}

	template<typename T=LayoutNode>
	T* CreateChild(const HNode* hNodeChild, const InitData& init)
	{
		T* lNodeChild = new T(hNodeChild, init);
		if (lNodeChild->IsValid())
		{
			mChildNodes.push_back(lNodeChild);
			return lNodeChild;
		}
		else
		{
			delete lNodeChild;
			return nullptr;
		}
	}

	static constexpr int Layout_NodeType = 'NODE';
	virtual int Layout_GetType() const { return Layout_NodeType; }

	virtual bool IsValid() const { return true; }

	// once our entire LayoutNode hierachy has been created (ie. all mChildNodes[]),
	// recursively call this, to create and attach controls
	UIControl* VisitNodeAndCreateRoot(bool isRoot);

	// create the main control
	// - all layout nodes need a root control
	// - containers only care about root controls (ie. replaces some of the UIControl::GetNeedsAdd() logic)
	virtual UIControl* CreateRootControl() = 0;
	// UINode/UIDeviceNodes are slightly different: 
	// - their contents is not created from LayoutNodes
	// - they do still have a single RootControl (eg. a frame/hbox)
	// - but all their other controls can be conisdered supplemental (and are parented to the root)
	virtual bool CreateControls(std::vector<UIControl*>& outControls) { return false; } // TODO: should take baseclass UIFactory::State instead of derived GtkUIFactoryState
	// containers are a bit fiddly to setup currently, as there aren't concrete types we can easily create on the stack
	// so we instead add these virtuals to handle this
	// only container types need implement these functions
	virtual UIContainer::Setup* Container_CreateSetup() { return nullptr; }
	virtual void Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) {}
	virtual void Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup) {}

	virtual void PostAttach() {}

protected:
	friend class UINode;
	friend class LinearLayoutNode;

	std::string mName;
	std::string mID;
	struct PackingForParent
	{
		bool mFill = false;
	} mPackingForParent;

	std::vector<LayoutNode*> mChildNodes;
	std::vector<UIControl*> mControls;
};

class StackLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, struct StackLayoutNode* lNode, const LayoutNode::InitData& init);

	StackLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int Layout_NodeType = 'STAK';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual UIControl* CreateRootControl() override;
	virtual UIContainer::Setup* Container_CreateSetup() override;
	virtual void Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup) override;
	
private:
	struct PageData
	{
		std::string mPageName;
		std::string mPageIcon;
	};
	std::vector<PageData> mPageData;
};

class SeparatorLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, struct SeparatorLayoutNode* lNode, const LayoutNode::InitData& init);

	SeparatorLayoutNode(const HNode* hNode, const InitData& init) : LayoutNode(hNode, init) {}

	static constexpr int Layout_NodeType = 'SEPA';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual UIControl* CreateRootControl() override;
};

class GridLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, struct GridLayoutNode* lNode, const LayoutNode::InitData& init);

	GridLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int Layout_NodeType = 'GRID';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual UIControl* CreateRootControl() override;
	virtual UIContainer::Setup* Container_CreateSetup() override;
	virtual void Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup) override;

private:
	std::map<LayoutNode*, int> mChildToColumn;
};

class LinearLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, LinearLayoutNode* lNode, const LayoutNode::InitData& init);

	LinearLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int Layout_NodeType = 'LINE';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual UIControl* CreateRootControl() override;
	virtual UIContainer::Setup* Container_CreateSetup() override;
	virtual void Container_AddChild(UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_AttachChildNodes(UIContainer* rootControl, UIContainer::Setup* setup) override;

private:
	EOrientation mOrientation = EOrientation::Vertical;
	bool mFill = true;
};

class DeviceLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, DeviceLayoutNode* lNode, const LayoutNode::InitData& init);

	DeviceLayoutNode(const HNode* hNode, const InitData& init);

	virtual bool IsValid() const override;
	virtual UIControl* CreateRootControl() override;
	virtual bool CreateControls(std::vector<UIControl*>& outControls) override;
	virtual void PostAttach() override;

	static constexpr int Layout_NodeType = 'DEVI';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

private:
	Device* mDevice = nullptr;
	//UIBoxContainer::Setup* mBoxSetup = nullptr;
	LiveDevice* mLiveDevice = nullptr;
	static int gBadID;
};

class UIMain;

void Layout_UIInit(UIMain* uiMain); // replaces direct call to UINodeLayoutNode::Static_Init()
void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init);
UIControl* Layout_Populate();
void Layout_Free();
