#pragma once
#include "common.h"
#include "worker.h"
#include "device/device.h" // for DeviceMessage::Event enum
#include <gtk/gtk.h>

struct UIState;
class  Device;
struct Page;

struct UIDevice
{
	UIDevice(Device* device, const std::string& friendlyName, const Page* page)
		: mDevice(device)
		, mFriendlyName(friendlyName)
		, mPage(page)
	{
	}
	~UIDevice()
	{
		//delete mDevice; << can't do this here due to copy ctor use during add
	}

	void CreateUI(GtkWidget* grid, int row, int col, bool gutterMode);
	void uninit_fill(UIState& uiState);
	void PostCreate();
	void ReadStateFromUI(UIState& uiState);
	void WriteStateToUI(const UIState& uiState, bool isRefresh = false);
	void SetRefreshing(bool refreshing);
	void RefreshUIFromDevice();

	Device* mDevice;
	std::string mFriendlyName;
	const Page* mPage;

	// TODO: store these as the derived types
	GtkWidget* mButton = nullptr;
	GtkWidget* mSlider = nullptr;

	bool OwnsWidget(GtkWidget* widget) const { return widget == mButton || widget == mSlider; }

	bool mRefreshing = false;
	bool mChangedSinceRefresh = false;

	static void Static_AddUninitDevice(Device* device, const std::string& label, const Page* page);
	static void Static_CreateUIForPage(GtkWidget* grid, GtkCssProvider* provider, const Page* page, bool gutterMode);
	static void Static_PostCreate();
	static void Static_RefreshStarted();
	static void Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid);
	static void Static_CleanUp();

	static void device_toggle(GtkWidget *widget, gpointer data);
	static void device_setvalue(GtkWidget* widget, gpointer data);
	static void device_common(GtkWidget *widget, gpointer data, DeviceMessage::Event event);

	static bool gInCallback;
};
