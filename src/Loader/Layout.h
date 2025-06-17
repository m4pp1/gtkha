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
			mName = hNode->mName;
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

	// things we call on the parent
	virtual void PopulateNodeCustom(GtkUIFactoryState& globals) { } // may change globals.mAttachParent
	virtual void PopulateNodePreChildCustom(LayoutNode* child, UIAttach& attach) { } // may change attach
	// things a parent calls on its child nodes
	virtual bool CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls) { return false; } // TODO: should take baseclass UIFactory::State instead of derived GtkUIFactoryState
	virtual void PostAttach() {}

	std::string mName;

	std::vector<LayoutNode*> mChild; // rename to mChildNodes[]?
	std::vector<UIControl*> mControls;
};

struct StackLayoutNode : LayoutNode
{
	StackLayoutNode(const HNode* hNode, const InitData& init);
	~StackLayoutNode();

	static constexpr int Layout_NodeType = 'STAK';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual void PopulateNodeCustom(GtkUIFactoryState& globals) override;
	virtual void PopulateNodePreChildCustom(LayoutNode* child, UIAttach& attach) override;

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

	virtual void PopulateNodeCustom(GtkUIFactoryState& globals) override;
};

struct GridLayoutNode : LayoutNode
{
	GridLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int Layout_NodeType = 'GRID';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual void PopulateNodeCustom(GtkUIFactoryState& globals) override;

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

	virtual void PopulateNodeCustom(GtkUIFactoryState& globals) override;

	GtkOrientation mOrientation = GTK_ORIENTATION_VERTICAL;
	bool mFill = true;
};

struct DeviceLayoutNode : LayoutNode
{
	DeviceLayoutNode(const HNode* hNode, const InitData& init);

	virtual bool IsValid() const override;
	virtual bool CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls) override;
	virtual void PostAttach() override;

	static constexpr int Layout_NodeType = 'DEVI';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	Device* mDevice = nullptr;
	LiveDevice* mLiveDevice = nullptr;
	static int gBadID;
};

class UIMain;

void Layout_UIInit(UIMain* uiMain); // replaces direct call to UINodeLayoutNode::Static_Init()
void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init);
void Layout_Populate(GtkWidget* parent, GtkCssProvider* provider);
void Layout_Free();
