#pragma once
#include "common.h"
#include "worker.h"
#include "device/device.h" // for DeviceMessage::Event enum
#include <gtk/gtk.h>

struct UIState;
class  Device;
struct Page;
class  GtkUIButton;
class  GtkUISlider;

class UIDevice
{
public:
	static void Static_AddUninitDevice(Device* device, const std::string& label, const Page* page);
	static void Static_CreateUIForPage(GtkWidget* grid, GtkCssProvider* provider, const Page* page, bool gutterMode);
	static void Static_PostCreate();
	static void Static_RefreshStarted();
	static void Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid);
	static void Static_CleanUp();

protected:
	// these can be private, but are just the methods called by static functions,
	// separating from methods called interally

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

private:
	Device* mDevice;
	std::string mFriendlyName;
	const Page* mPage;

	// TODO: possibly store these in some kind of array. CreateUI() and OwnsWidget() should be all that need these now
	// we currently also need to use the specific types (rather than GtkUIControl) so we can get the correctly resolved derived state inside its methods
	GtkUIButton* mButton = nullptr;
	GtkUISlider* mSlider = nullptr;

	void ReadStateFromUI(UIState& uiState);
	void WriteStateToUI(const UIState& uiState, bool isRefresh = false);
	void RefreshUIFromDevice();

	bool ProcessEvent(GtkWidget* widget, DeviceMessage::Event event);
	bool OwnsWidget(GtkWidget* widget) const;
	void UninitFillUIState(UIState& uiState);

	bool Refresh_SetChangedAndCheckCanApply(bool isRefresh);

	bool mRefreshing = false;
	bool mChangedSinceRefresh = false;

	static std::vector<UIDevice*> gUIDevices;

protected:
	friend class GtkUIButton;
	friend class GtkUISlider;
	static void Static_DeviceCommon(GtkWidget *widget, DeviceMessage::Event event);
	static bool gInCallback;
};
