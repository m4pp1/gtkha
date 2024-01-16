#pragma once
#include "common.h"
#include "worker.h"
#include "page.h"
#include "device/device.h" // for DeviceMessage::Event enum
#include <gtk/gtk.h>

struct UIState;
class Device;

struct UIDevice
{
	UIDevice(Device* device, bool manualTick, const std::string& friendlyName, Page page)
		: mDevice(device)
		, mManualTick(manualTick)
		, mFriendlyName(friendlyName)
		, mPage(page)
	{
	}
	~UIDevice()
	{
		//delete mDevice; << can't do this here due to copy ctor use during add
	}

	void CreateUI(GtkWidget* grid, int row, int col); // original
	void AttachUI(GtkWidget* button, GtkWidget* slider); // newui
	void ReadStateFromUI(UIState& uiState);
	void WriteStateToUI(const UIState& uiState, bool isRefresh = false);
	void SetRefreshing(bool refreshing);
	void RefreshUIFromDevice();

	Device* mDevice;
	std::string mFriendlyName;
	Page mPage;
	bool mManualTick;

	// TODO: store these as the derived types
	GtkWidget* mButton = nullptr;
	GtkWidget* mSlider = nullptr;

	bool mRefreshing = false;
	bool mChangedSinceRefresh = false;

	static void Static_AddUninitDevice(Device* device, bool manualTick, const std::string& label, Page page);
	static void Static_CreateUIForPage(GtkWidget* grid, GtkCssProvider* provider, const Page page);
	static void Static_ManualTick();
	static void Static_RefreshStarted();
	static void Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid);
	static void Static_CleanUp();

	static void device_toggle(GtkWidget *widget, gpointer data);
	static void device_setvalue(GtkWidget* widget, gpointer data);
	static void device_common(GtkWidget *widget, gpointer data, DeviceMessage::Event event);

	static bool gInCallback;
};
