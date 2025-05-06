#pragma once
#include "common.h"
#include <gtk/gtk.h>
#include "UI/GTK/GTKUIFactory.h"
#include "Util/Config/HNode.h"

class  Device;
class  LiveDevice;
class  RefreshHandler;

#if 0
// terrible baseclass name, but feels like abstraction is going in the right direction
class Layout
{
public:
	struct DeviceData
	{
		std::string mPath;
		Device* mDevice;
		LiveDevice* mLiveDevice;
		int mColumn;
	};

	Layout();
	~Layout();

	static Layout* CreateLayoutFromNode(const HNode* node, GtkOrientation orientation);
	virtual void CreateDevices(const HNode* iterNode, RefreshHandler& refresh) = 0;

	void CreatePage(GtkWidget* box, GtkCssProvider* provider);

	//const std::vector<Layout*> GetLayouts() const { return mChildLayouts; }

protected:
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, const std::vector<Layout::DeviceData>& deviceDatas) = 0;

	void Internal_CreateDevices(const HNode* node, DeviceData& deviceData, RefreshHandler& refresh);

private:
	std::string BuildPath(const HNode* node);

private:
	static int gBadID;
	std::vector<Layout*> mChildLayouts;
	std::vector<DeviceData> mChildDevices;
};
#else

// TODO: move these into respective structs
static constexpr int NodeType_None = 'NODE';
static constexpr int NodeType_Grid = 'GRID';
static constexpr int NodeType_GridColumn = 'GCOL';
static constexpr int NodeType_Linear = 'LINE';
static constexpr int NodeType_Device = 'DEVI';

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

	LayoutNode(const HNode* hNode)
	{
		if (hNode)
			mName = hNode->mName;
	}

	template<typename T=LayoutNode>
	T* CreateChild(const HNode* hNodeChild, PageData* pageData = nullptr)
	{
		T* lNodeChild = new T(hNodeChild);
		lNodeChild->mPageData = pageData;
		mChild.push_back(lNodeChild);
		return lNodeChild;
	}

	void CreatePage(GtkWidget* box, GtkCssProvider* provider) const; // legacy CreatePage() entry point used by Location

	virtual int GetType() const { return NodeType_None; }
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals) const { return nullptr; }
};

struct GridLayoutNode : LayoutNode
{
	GridLayoutNode(const HNode* hNode);

	virtual int GetType() const override { return NodeType_Grid; }
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals) const override;
};

struct GridColumnLayoutNode : LayoutNode
{
	GridColumnLayoutNode(const HNode* hNode) : LayoutNode(hNode) {}
	virtual int GetType() const override { return NodeType_GridColumn; }
};

struct LinearLayoutNode : LayoutNode
{
	LinearLayoutNode(const HNode* hNode);

	GtkOrientation mOrientation = GTK_ORIENTATION_VERTICAL;

	virtual int GetType() const override { return NodeType_Linear; }
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals) const override;
};

struct DeviceLayoutNode : LayoutNode
{
	DeviceLayoutNode(const HNode* hNode);

	void SetDevice(Device* device);

	Device* mDevice;
	LiveDevice* mLiveDevice;

	virtual int GetType() const override { return NodeType_Device; }
};

struct InitData
{
	InitData(RefreshHandler& refresh)
		: mRefresh(refresh)
	{
	}

	RefreshHandler& mRefresh;
};

void LayoutLoad_Root(const HNode* hNode, LayoutNode* lNode, const InitData& init);
void Layout_CreatePages(); // TODO: remove Page and Location entirely
#endif
