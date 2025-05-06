#pragma once
#include "common.h"
#include <gtk/gtk.h>
#include "UI/GTK/GTKUIFactory.h"
#include "Util/Config/HNode.h"

class  Device;
class  LiveDevice;
class  RefreshHandler;
struct Sidebar;

struct InitData
{
	InitData(RefreshHandler& refresh)
		: mRefresh(refresh)
	{
	}

	RefreshHandler& mRefresh;
};

struct PageData
{
	std::string mPageName;
	std::string mPageIcon;
};

struct LayoutNode
{
	std::string mName;
	PageData* mPageData = nullptr;

	std::vector<LayoutNode*> mChild;

	LayoutNode(const HNode* hNode, const InitData& init)
	{
		if (hNode)
			mName = hNode->mName;
	}
	virtual ~LayoutNode()
	{
		delete mPageData;

		for (LayoutNode* child : mChild)
			delete child;
	}

	template<typename T=LayoutNode>
	T* CreateChild(const HNode* hNodeChild, const InitData& init, PageData* pageData = nullptr)
	{
		T* lNodeChild = new T(hNodeChild, init);
		if (lNodeChild->IsValid())
		{
			lNodeChild->mPageData = pageData;
			mChild.push_back(lNodeChild);
			return lNodeChild;
		}
		else
		{
			delete lNodeChild;
			return nullptr;
		}
	}

	void CreatePage(GtkWidget* box, GtkCssProvider* provider); // legacy CreatePage() entry point used by Location

	static constexpr int NodeType = 'NODE';
	virtual int GetType() const { return NodeType; }
	virtual bool IsValid() const { return true; }

	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, bool& outRecurse) { return nullptr; }
};

struct StackLayoutNode : LayoutNode
{
	StackLayoutNode(const HNode* hNode, const InitData& init);
	~StackLayoutNode();

	static constexpr int NodeType = 'STAK';
	virtual int GetType() const override { return NodeType; }

	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, bool& outRecurse) override;

	Sidebar* mSidebar = nullptr;
	GtkWidget* mStack = nullptr;
};

struct SeparatorLayoutNode : LayoutNode
{
	SeparatorLayoutNode(const HNode* hNode, const InitData& init) : LayoutNode(hNode, init) {}

	static constexpr int NodeType = 'SEPA';
	virtual int GetType() const override { return NodeType; }

	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, bool& outRecurse) override;
};

struct GridLayoutNode : LayoutNode
{
	GridLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int NodeType = 'GRID';
	virtual int GetType() const override { return NodeType; }

	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, bool& outRecurse) override;
};

struct GridColumnLayoutNode : LayoutNode
{
	GridColumnLayoutNode(const HNode* hNode, const InitData& init) : LayoutNode(hNode, init) {}

	static constexpr int NodeType = 'GCOL';
	virtual int GetType() const override { return NodeType; }
};

struct LinearLayoutNode : LayoutNode
{
	LinearLayoutNode(const HNode* hNode, const InitData& init);

	GtkOrientation mOrientation = GTK_ORIENTATION_VERTICAL;

	static constexpr int NodeType = 'LINE';
	virtual int GetType() const override { return NodeType; }

	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, bool& outRecurse) override;

	bool mFill = true;
};

struct DeviceLayoutNode : LayoutNode
{
	DeviceLayoutNode(const HNode* hNode, const InitData& init);

	virtual bool IsValid() const override;

	void SetDevice(Device* device);

	Device* mDevice = nullptr;
	LiveDevice* mLiveDevice = nullptr;
	static int gBadID;

	static constexpr int NodeType = 'DEVI';
	virtual int GetType() const override { return NodeType; }
};

void LayoutLoad_Root(const HNode* hNode, LayoutNode* lNode, const InitData& init);
void Layout_PopulatePages(GtkWidget* parent, GtkCssProvider* provider);
void FreeLayout();
