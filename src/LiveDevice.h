#pragma once
#include "common.h"
#include "Worker.h"
#include "Device/DeviceUI.h"
#include "Device/UIState.h"

typedef struct _GtkWidget GtkWidget;

struct UIState;
class  Device;
class  DeviceUI;
struct Page;
class  GtkUIControl;
struct GtkGlobals;

class LiveDevice
{
public:
	static void Static_Init();
	static void Static_AddUninitDevice(Device* device, const std::string& label, const Page* page);
	static void Static_CreateUIForPage(const GtkGlobals& globals, const Page* page, bool gutterMode);
	static void Static_CreateUIForMPD(const GtkGlobals& globals, const Page* page);
	static void Static_PostCreate();
	static void Static_RefreshStarted();
	static void Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid);
	static void Static_SyncUpdate();
	static void Static_CleanUp();

protected:
	// these can be private, but are just the methods called by static functions,
	// separating from methods called interally

	LiveDevice(Device* device, const std::string& friendlyName, const Page* page);
	~LiveDevice();

	void CreateUI(const GtkGlobals& globals, bool gutterMode);
	void PostCreate();

private:
	Device* mDevice;
	std::string mFriendlyName;
	const Page* mPage;
	DeviceUI* mDeviceUI;
	UIState mUIState;
	bool mSyncUpdate;

	std::vector<GtkUIControl*> mNativeControls;

	void ReadStateFromUI(UIState& uiState);
	void WriteStateToUI(const UIState& uiState, bool isRefresh = false);
	void RefreshUIFromDevice();

	void ProcessEvent(int propertyID);
	bool OwnsWidget(GtkWidget* widget) const;
	void UninitFillUIState(UIState& uiState);

	bool Refresh_SetChangedAndCheckCanApply(bool isRefresh);

	bool mRefreshing = false;
	bool mChangedSinceRefresh = false;

	static std::vector<LiveDevice*> gLiveDevices;

protected:
	friend class GtkUIControl;
	static void Static_DeviceCommon(GtkWidget *widget, int propertyID);
	static bool gInCallback;
};
