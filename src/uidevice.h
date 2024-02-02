#pragma once
#include "common.h"
#include "worker.h"
#include "device/device.h" // for DeviceMessage::Event enum
#include <gtk/gtk.h>

struct UIState;
class  Device;
struct Page;

class UIDevice
{
public:
	UIDevice(Device* device, const std::string& friendlyName, const Page* page)
		: mDevice(device)
		, mFriendlyName(friendlyName)
		, mPage(page)
	{
	}
	~UIDevice()
	{
		delete mDevice;
	}

	void CreateUI(GtkWidget* grid, GtkCssProvider* provider, int row, int col, bool gutterMode);
	void PostCreate();
	void ReadStateFromUI(UIState& uiState);
	void WriteStateToUI(const UIState& uiState, bool isRefresh = false);
	void RefreshUIFromDevice();

	static void Static_AddUninitDevice(Device* device, const std::string& label, const Page* page);
	static void Static_CreateUIForPage(GtkWidget* grid, GtkCssProvider* provider, const Page* page, bool gutterMode);
	static void Static_PostCreate();
	static void Static_RefreshStarted();
	static void Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid);
	static void Static_CleanUp();

private:
	Device* mDevice;
	std::string mFriendlyName;
	const Page* mPage;

	// TODO: store these as the derived types
	GtkWidget* mButton = nullptr;
	GtkWidget* mSlider = nullptr;

	bool OwnsWidget(GtkWidget* widget) const { return widget == mButton || widget == mSlider; }
	void UninitFillUIState(UIState& uiState);

	bool Refresh_SetChangedAndCheckCanApply(bool isRefresh);

	bool mRefreshing = false;
	bool mChangedSinceRefresh = false;

	static void DeviceCommon(GtkWidget *widget, gpointer data, DeviceMessage::Event event);

	static bool gInCallback;
	static std::vector<UIDevice*> gUIDevices;

protected:
	// TODO: move methods into respective GtkUI classes once they persist?
	friend class GtkUIButton;
	friend class GtkUISlider;
	static void DeviceToggle(GtkWidget *widget, gpointer data);
	static void DeviceSetValue(GtkWidget* widget, gpointer data);
};
