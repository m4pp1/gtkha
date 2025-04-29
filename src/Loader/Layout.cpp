#include "Loader/Layout.h"
#include "Loader/Main.h"
#include "Device/Live/LiveDevice.h"
#include "Device/Live/Page.h"
#include "Device/BaseClasses/Device.h"
#include "UI/GTK/GTKUIControl.h"
#include "UI/GTK/GTKUIMain.h"
#include "Util/atoi_safe.h"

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
