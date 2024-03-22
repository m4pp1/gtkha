#pragma once
#include "common.h"
#include "Worker.h"
#include "Device/DeviceUI.h"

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
	static void Static_Init(UIFactory* uiFactory);
	static void Static_AddUninitDevice(Device* device, const std::string& label, const Page* page);
	static void Static_GetDevicesForPage(const Page* page, std::vector<LiveDevice*>& outDevices);
	static void Static_PostCreate();
	static void Static_RefreshStarted();
	static void Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid);
	static void Static_SyncUpdate();
	static void Static_CleanUp();

	Device* GetDevice() { return mDevice; }
	std::vector<GtkUIControl*>& GetControls() { return mNativeControls; }
	void CreateUI(const GtkGlobals& globals, bool& useExpandPackingInParent);

protected:
	// these can be private, but are just the methods called by static functions,
	// separating from methods called interally

	LiveDevice(Device* device, const std::string& friendlyName, const Page* page);
	~LiveDevice();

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

	void ProcessEvent(int ctrlID);
	bool OwnsWidget(GtkWidget* widget) const;
	void UninitFillUIState(UIState& uiState);

	bool Refresh_SetChangedAndCheckCanApply(bool isRefresh);

	bool mRefreshing = false;
	bool mChangedSinceRefresh = false;

	static std::vector<LiveDevice*> gLiveDevices;
	static UIFactory* gUIFactory;

protected:
	friend class GtkUIControl;
	static void Static_DeviceCommon(GtkWidget *widget, int ctrlID);
	static bool gInCallback;
};
