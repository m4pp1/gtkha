#include "Loader/Layout.h"
#include "Loader/Main.h"
#include "Device/Live/LiveDevice.h"
#include "Device/Live/Page.h"
#include "Device/BaseClasses/Device.h"
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIMain.h"
#include "Util/atoi_safe.h"

#if 0
enum class EPageLayout
{
	Linear,
	Grid,
};

bool PageLayoutFromString(const char* text, EPageLayout& outPageLayout)
{
	if (!strcmp(text, "linear"))
		outPageLayout = EPageLayout::Linear;
	else if (!strcmp(text, "grid"))
		outPageLayout = EPageLayout::Grid;
	else
		return false;

	return true;
}

bool PageLayoutFromNode(const HNode* node, EPageLayout& pageLayout)
{
	if (const char* value = node->GetValue("layout"))
		if (PageLayoutFromString(value, pageLayout))
			return true;
	return false;
}

//
// DeviceData::mColumn has no meaning
// in yaml: children are devices
//

class LinearLayout : public Layout
{
public:
	LinearLayout(GtkOrientation orientation)
		: Layout()
		, mOrientation(orientation)
	{
	}

	virtual void CreateDevices(const HNode* iterNode, RefreshHandler& refresh) override
	{
		DeviceData data;
	
		Internal_CreateDevices(iterNode, data, refresh);
	}

protected:	
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, const std::vector<Layout::DeviceData>& deviceDatas) override
	{
		GtkWidget* box = gtk_box_new(mOrientation, 0);

		// fix for box's container_add doesn't auto-fill
		if (GTK_IS_BOX(globals.mAttachParent))
			gtk_box_pack_start(GTK_BOX(globals.mAttachParent), box, true, true, 0);
		else
			gtk_container_add(GTK_CONTAINER(globals.mAttachParent), box);

		// patch parent, see comment in GridLayout::CreatePage()
		GtkWidget* oldParent = globals.mAttachParent;
		globals.mAttachParent = box;

		for(const Layout::DeviceData& data : deviceDatas)
		{
			std::vector<UIControl*> controls;
			bool shouldFillParent = false;
			data.mLiveDevice->CreateUI(&globals, controls, shouldFillParent);

			bool packExpand = false;
			bool packFill = false;
			int packPadding = 5; // previously we used grid, which assumed spacing 0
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

private:
	GtkOrientation mOrientation;
};


//
// each child LiveDevice has an mColumn
// in yaml: children are the columns, column's children are devices
//

class GridLayout : public Layout
{
public:
	GridLayout() : Layout() {}

	virtual void CreateDevices(const HNode* iterNode, RefreshHandler& refresh) override
	{
		DeviceData data;
	
		for(const HNode* columnNode : iterNode->mChildren)
		{
			int column;
			bool ok = atoi_safe(columnNode->mName.c_str(), column);
			assert(ok);
	
			data.mColumn = column;
	
			Internal_CreateDevices(columnNode, data, refresh);
		}
	}

protected:	
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, const std::vector<Layout::DeviceData>& deviceDatas) override
	{
		GtkWidget* grid = gtk_grid_new();
		gtk_container_add(GTK_CONTAINER(globals.mAttachParent), grid);
	
		// temporarily patch globals.mAttachParent to be the grid (as we're adding a level of hierarchy).
		// note that in CreateUI() through to GtkUIControl creation it will only be the prospective parent.
		// it can only be assumed actually attached in GtkUIControl::PostAttach() later.
		// possibly we could make this less weird by copy-ctor'ing globals and passing the copied one
		GtkWidget* oldParent = globals.mAttachParent;
		globals.mAttachParent = grid;
	
		static const int MaxColumns = 2;
		int row[MaxColumns]; // row number for each of the columns
		memset(row, 0, sizeof(row));
	
		for(const Layout::DeviceData& data : deviceDatas)
		{
			Device* device = data.mDevice;
	
			int colIdx = data.mColumn;
			int rowIdx = row[colIdx];
			
			std::vector<UIControl*> controls;
			bool dummy;
			data.mLiveDevice->CreateUI(&globals, controls, dummy);
	
			// each column in the .ini is actually two columns of grid; button + slider (slider is optional)
			for(int x = 0; x < std::min(controls.size(), (size_t)2); ++x)
			{
				UIControl* control = controls[x];
				GtkUIControl* native = (GtkUIControl*)control->mImpl;
	
				{
					GtkWidget* widget = native->GetWidget();
	
					gtk_grid_attach(GTK_GRID(grid), widget, colIdx * MaxColumns + x, rowIdx, 1, 1);
				}
			}
	
			row[colIdx]++;
		}
	
		globals.mAttachParent = oldParent;
	
		return grid;
	}
	
};

//
// Layout
//

int Layout::gBadID = 0;

Layout::Layout()
{
}

Layout::~Layout()
{
	for (Layout* child : mChildLayouts)
		delete child;

	mChildLayouts.clear();
}

Layout* Layout::CreateLayoutFromNode(const HNode* node, GtkOrientation orientation)
{
	EPageLayout layout;
	if (PageLayoutFromNode(node, layout))
	{
		switch(layout)
		{
		case EPageLayout::Grid:
			return new GridLayout;
			break;
		case EPageLayout::Linear:
			{
				// note: param 'orientation' is now a default
				if (const char* value = node->GetValue("orient"))
					if (!strcmp(value, "vertical")) // beware: this string exists elsewhere
						orientation = GTK_ORIENTATION_VERTICAL;
					else if (!strcmp(value, "horizontal"))
						orientation = GTK_ORIENTATION_HORIZONTAL;
					else
						assert(false);

				return new LinearLayout(orientation);
			}
			break;
		default:
			assert(false);
		}
	}

	return nullptr;
}

void Layout::CreatePage(GtkWidget* box, GtkCssProvider* provider)
{
	GtkUIFactoryState globals;
	globals.mAttachParent = box;
	globals.mProvider = provider;
	// globals.mCallbackParam will be set later

	GtkWidget* container = CreatePage(globals, mChildDevices);

	for(const Layout::DeviceData& data : mChildDevices)
	{
		data.mLiveDevice->PostAttach();
	}

	// recurse
	for(Layout* layout : mChildLayouts)
	{
		layout->CreatePage(container, provider);
	}
}

void Layout::Internal_CreateDevices(const HNode* node, DeviceData& deviceData, RefreshHandler& refresh)
{
	for(const HNode* child : node->mChildren)
	{
		if (Layout* layout = CreateLayoutFromNode(child, GTK_ORIENTATION_VERTICAL)) // TODO: horrible hack
		{
			// recurse
			layout->CreateDevices(child, refresh);

			mChildLayouts.push_back(layout);
		}
		else if (Device* device = CreateDevice(child, refresh))
		{
			deviceData.mPath = BuildPath(child);
			deviceData.mDevice = device;

			int badID = gBadID++;
			printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
			device->mIDInt = badID;
			
			deviceData.mLiveDevice = LiveDevice::Static_AddUninitDevice(
				device, 
				std::string(device->mName.mText),
				deviceData.mPath);

			// hopefuly remove LiveDevice::Static_GetDevicesForPage()
			mChildDevices.push_back(deviceData);
		}
	}
}

std::string Layout::BuildPath(const HNode* node)
{
	std::vector<const HNode*> nodes;
	for(const HNode* visit = node; visit; visit = visit->mParent)
		nodes.push_back(visit);

	std::string path;
	for(int i = nodes.size() - 1; i >= 0; --i)
	{
		path += nodes[i]->mName;
		if (i)
			path += ".";
	}

	return path;
}
#else
static void LayoutLoad_Fail(const HNode* hNode)
{
	std::vector<std::string> names;
	for(const HNode* hNodeVisit = hNode; hNodeVisit; hNodeVisit = hNodeVisit->mParent)
	{
		if (names.size())
			names.push_back(".");

		names.push_back(hNodeVisit->mName);
	}

	std::string fullName;
	for(std::vector<std::string>::reverse_iterator iter = names.rbegin(); iter != names.rend(); ++iter)
		fullName.append(*iter);

	assertm(false, "unrecognised node type %s\n", fullName.c_str()); // TODO: probably a line number is more useful as barely anything is unique now
}

static void LayoutLoad_Grid(const HNode* hNode, GridLayoutNode* lNode, const InitData& init);

static void LayoutLoad_Linear(const HNode* hNode, LinearLayoutNode* lNode, const InitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "grid")
			LayoutLoad_Grid(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild), init);
		else if (hNodeChild->mName == "linear")
			LayoutLoad_Linear(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild), init);
		else
		{
			// TODO: de-dupe #1
			if (Device* device = CreateDevice(hNodeChild, init.mRefresh))
			{
				DeviceLayoutNode* lNodeChild = lNode->CreateChild<DeviceLayoutNode>(hNodeChild);
				lNodeChild->SetDevice(device);
			}
			else
				LayoutLoad_Fail(hNodeChild);
		}
	}
}

static void LayoutLoad_GridColumn(const HNode* hNode, GridColumnLayoutNode* lNode, const InitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		// TODO: de-dupe #2
		if (Device* device = CreateDevice(hNodeChild, init.mRefresh))
		{
			DeviceLayoutNode* lNodeChild = lNode->CreateChild<DeviceLayoutNode>(hNodeChild);
			lNodeChild->SetDevice(device);
		}
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

// children are columns
static void LayoutLoad_Grid(const HNode* hNode, GridLayoutNode* lNode, const InitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "col")
			LayoutLoad_GridColumn(hNodeChild, lNode->CreateChild<GridColumnLayoutNode>(hNodeChild), init);
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

LayoutNode* gRoot;

void LayoutLoad_Root(const HNode* hNode, LayoutNode* lNode, const InitData& init)
{
	gRoot = lNode;

	for(const HNode* hNodeChild : hNode->mChildren)
	{
		PageData* pageData = nullptr;
		if (hNodeChild->GetValue("pageName"))
		{
			pageData = new PageData;
			pageData->mPageName = hNodeChild->GetValue("pageName");
			pageData->mPageIcon = hNodeChild->GetValue("pageIcon");
		}

		if (hNodeChild->mName == "grid")
			LayoutLoad_Grid(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, pageData), init);
		else if (hNodeChild->mName == "linear")
			LayoutLoad_Linear(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, pageData), init);
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

void Layout_CreatePages()
{
	for(const LayoutNode* node : gRoot->mChild)
	{
		Page* page = new Page;
		if (const PageData* pageData = node->mPageData)
		{
			page->mName = pageData->mPageName;
			page->mIcon = pageData->mPageIcon;
			page->mLocation = EPageLocation::Stack;
		}
		else
		{
			page->mName = "_gutter";
			page->mLocation = EPageLocation::Gutter;
		}
		page->mLayout = node;
		Page::gPages.push_back(page);
	}
}

void LayoutNode::CreatePage(GtkWidget* box, GtkCssProvider* provider) const
{
	GtkUIFactoryState globals;
	globals.mAttachParent = box;
	globals.mProvider = provider;
	// globals.mCallbackParam will be set later

	GtkWidget* container = CreatePage(globals/*, mChildDevices*/);
	//assert(container);

	for(LayoutNode* child : mChild)
		if (child->GetType() == DeviceLayoutNode::NodeType)
		{
			DeviceLayoutNode* deviceNode = (DeviceLayoutNode*)child;
			deviceNode->mLiveDevice->PostAttach();
		}

	// recurse
	for(LayoutNode* layout : mChild)
	{
		layout->CreatePage(container, provider);
	}
}

//
//
//

GridLayoutNode::GridLayoutNode(const HNode* hNode)
	: LayoutNode(hNode)
{
}

GtkWidget* GridLayoutNode::CreatePage(GtkUIFactoryState& globals) const
{
	GtkWidget* grid = gtk_grid_new();
	gtk_container_add(GTK_CONTAINER(globals.mAttachParent), grid);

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
			if (cellNode->GetType() == DeviceLayoutNode::NodeType)
			{
				DeviceLayoutNode* deviceNode = (DeviceLayoutNode*)cellNode;

				int rowIdx = row[colIdx];
				
				std::vector<UIControl*> controls;
				bool dummy;
				deviceNode->mLiveDevice->CreateUI(&globals, controls, dummy);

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
		}

		colIdx++;
	}

	globals.mAttachParent = oldParent;

	return grid;
}

//
//
//

LinearLayoutNode::LinearLayoutNode(const HNode* hNode)
	: LayoutNode(hNode)
{
	if (const char* value = hNode->GetValue("orient"))
	if (!strcmp(value, "vertical")) // beware: this string exists elsewhere
		mOrientation = GTK_ORIENTATION_VERTICAL;
	else if (!strcmp(value, "horizontal"))
		mOrientation = GTK_ORIENTATION_HORIZONTAL;
	else
		assert(false);
}

GtkWidget* LinearLayoutNode::CreatePage(GtkUIFactoryState& globals) const
{
	GtkWidget* box = gtk_box_new(mOrientation, 0);

	// fix for box's container_add doesn't auto-fill
	if (GTK_IS_BOX(globals.mAttachParent))
		gtk_box_pack_start(GTK_BOX(globals.mAttachParent), box, true, true, 0);
	else
		gtk_container_add(GTK_CONTAINER(globals.mAttachParent), box);

	// patch parent, see comment in GridLayout::CreatePage()
	GtkWidget* oldParent = globals.mAttachParent;
	globals.mAttachParent = box;

	for(LayoutNode* child : mChild)
	{
		if (child->GetType() == DeviceLayoutNode::NodeType)
		{
			DeviceLayoutNode* device = (DeviceLayoutNode*)child;

			std::vector<UIControl*> controls;
			bool shouldFillParent = false;
			device->mLiveDevice->CreateUI(&globals, controls, shouldFillParent);

			bool packExpand = false;
			bool packFill = false;
			int packPadding = 5; // previously we used grid, which assumed spacing 0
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
	}

	globals.mAttachParent = oldParent;

	return box;
}

//
//
//

int gBadID = 0;

DeviceLayoutNode::DeviceLayoutNode(const HNode* hNode)
	: LayoutNode(hNode)
{
	// - we have already created the Device at this point (because that's the only mechanism we have of validating that the node is a Device)
	//   so we can't create a Device here
	// - equally, we don't have the Device pointer, as it's tricky to get in, so we can't do SetDevice() logic
}

void DeviceLayoutNode::SetDevice(Device* device)
{
	std::string path; // TODO: from (something)

	mDevice = device;

	int badID = gBadID++;
	printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
	device->mIDInt = badID;
	
	mLiveDevice = LiveDevice::Static_AddUninitDevice(
		device, 
		std::string(device->mName.mText),
		path);
}

#endif