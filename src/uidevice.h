#pragma once
#include "common.h"
#include "worker.h"
#include "device/device.h" // for DeviceMessage::Event enum

typedef struct _GtkWidget GtkWidget;

struct UIState;
class  Device;
struct Page;
class  GtkUIControl;
struct GtkGlobals;

class UIDevice
{
public:
	static void Static_Init();
	static void Static_AddUninitDevice(Device* device, const std::string& label, const Page* page);
	static void Static_CreateUIForPage(const GtkGlobals& globals, const Page* page, bool gutterMode);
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

	void CreateUI(const GtkGlobals& globals, int row, int col, bool gutterMode);
	void PostCreate();

private:
	Device* mDevice;
	std::string mFriendlyName;
	const Page* mPage;

	std::vector<GtkUIControl*> mControls;
	GtkUIControl* FindControlWithID(int id);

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
	friend class GtkUIControl;
	static void Static_DeviceCommon(GtkWidget *widget, DeviceMessage::Event event);
	static bool gInCallback;
};
