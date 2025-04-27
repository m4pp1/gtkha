#pragma once
#include "common.h"
#include "UI/UIFactory.h"

class  Device;
class  DeviceUI;
struct Page;
class  UIMain;

// LiveDevice: Device and DeviceUI requested to be included in the UI via a layout file
// - Layout has specified DeviceFactory Name and Device ID to create
// - On CreateUI (GTK Activate), for each Device we'll use its DeviceFactory to create a corresponding DeviceUI
// - Registered DeviceFactory/Reader classes later run their Refresh (on 'Worker' thread)
//   then provide us a list of what they found
// - If we can match the Device by ID to one of ours, we'll refresh our Device
//   from the data gathered by that one
// Note that LiveDevices are grouped by Page (the 'Gutter' is also a Page)
class LiveDevice
{
public:
	static void Static_Init(UIMain* uiMain);
	static LiveDevice* Static_AddUninitDevice(Device* device, const std::string& label, const Page* page, const int column);
	//static void Static_GetDevicesForPage(const Page* page, std::vector<LiveDevice*>& outDevices);
	static void Static_PostCreate();
	static void Static_RefreshStarted(std::vector<Device*>& refreshDevices);
	static void Static_RefreshCompleted(std::vector<Device*>& refreshDevices, std::vector<Device*> newDevices, bool isValid);
	static void Static_SyncUpdate();
	static void Static_CleanUp();

	Device* GetDevice() { return mDevice; }
	const int GetColumn() const { return mColumn; }
	void CreateUI(UIFactory::State* globals, std::vector<UIControl*>& outControls, bool& outShouldFillParent);
	void PostAttach();

protected:
	// these can be private, but are just the methods called by static functions,
	// separating from methods called interally
	LiveDevice(Device* device, const std::string& friendlyName, const Page* page, const int column);
	~LiveDevice();
	bool NeedsRefresh(std::vector<Device*>& refreshDevices) const;

	void PostCreate();

private:
	Device* mDevice;
	std::string mFriendlyName;
	const Page* mPage;
	int mColumn;
	DeviceUI* mDeviceUI;
	bool mSyncUpdate;

	void CopyNativeToUIControl();
	void CopyUIControlToNative(bool isRefresh = false);
	void RefreshUIFromDevice();

	void ProcessEvent(UIControl* control);

	bool Refresh_SetChangedAndCheckCanApply(bool isRefresh);

	bool mRefreshing = false;
	bool mChangedSinceRefresh = false;
	bool mHadCreateUI = false;

	static std::vector<LiveDevice*> gLiveDevices;
	static UIMain* gUIMain;

protected:
	friend class GtkUIControl;
	static void Static_DeviceCommon(void* param, UIControl* control);
	static bool gInCallback;
};
