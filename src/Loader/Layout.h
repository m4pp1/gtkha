#pragma once
#include "common.h"
#include <gtk/gtk.h>
#include "Device/Live/Page.h" // EPageLayout (which could probably move here)
#include "UI/GTK/GTKUIFactory.h"
#include "Util/Config/HNode.h"

class  Device;
class  LiveDevice;
class  RefreshHandler;

bool PageLayoutFromNode(const HNode* node, EPageLayout& pageLayout);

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

	Layout() {}

	virtual void CreateDevices(const HNode* iterNode, RefreshHandler& refresh) = 0;

	void CreatePage(GtkWidget* box, GtkCssProvider* provider);

	static Layout* CreateLayoutFromNode(const HNode* node, GtkOrientation orientation);

	std::vector<DeviceData>& GetChildDevices() { return mChildDevices; }
	const std::vector<Layout*> GetLayouts() const { return mChildLayouts; }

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

//
// DeviceData::mColumn has no meaning
// in yaml: children are devices
//

class LinearLayout : public Layout
{
public:
	LinearLayout(GtkOrientation orientation);

	virtual void CreateDevices(const HNode* iterNode, RefreshHandler& refresh) override;

protected:	
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, const std::vector<Layout::DeviceData>& deviceDatas) override;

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

	virtual void CreateDevices(const HNode* iterNode, RefreshHandler& refresh) override;

protected:	
	virtual GtkWidget* CreatePage(GtkUIFactoryState& globals, const std::vector<Layout::DeviceData>& deviceDatas) override;
};
