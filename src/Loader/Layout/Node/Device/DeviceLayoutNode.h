// - supports original DeviceUI/Device/[Source|Reader] setup, and by necessity uses DeviceMessage (not UINodeMessage)
// - originally everything used this 'LiveDevice' design, 
//   but requiring multiple classes per thing became unwieldy, so this is no longer the case
//   - those following BasicDevice can use BasicDeviceUILayoutNode (eg. hue - script or native, alsa, mpdvolume)
//   - others which just had empty Device and [Source|Reader] implementations have been reworked as 'UILayoutNode' classes

#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"

class  Device;
class  DeviceUI;

class DeviceLayoutNode : public LayoutNode
{
public:
	static void Static_Init(UIMain* uiMain);
	DeviceLayoutNode() : LayoutNode() {}
	~DeviceLayoutNode();
	static void Static_CleanUp();

	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;
	static void Static_PostCreate();

	static void Static_RefreshStarted(std::vector<Device*>& refreshDevices);
	static void Static_RefreshCompleted(std::vector<Device*>& refreshDevices, std::vector<Device*> newDevices, bool isValid);
	
	static void Static_SyncUpdate();

	static constexpr int Layout_NodeType = 'DEVI';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual bool CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls) override;
	virtual void PostAttach() override;

private:
	static void Static_DeviceCommon(void* param, UIControl* control);
	void ProcessEvent(UIControl* control);

	void CreateUI(std::vector<UIControl*>& outControls, bool& outShouldFillParent);
	void PostCreate();

	void CopyNativeToUIControl();
	void CopyUIControlToNative(bool isRefresh = false);

	bool NeedsRefresh(std::vector<Device*>& refreshDevices) const;
	bool Refresh_SetChangedAndCheckCanApply(bool isRefresh);
	void RefreshUIFromDevice();
	bool mRefreshing = false;
	bool mChangedSinceRefresh = false;

private:
	static std::vector<DeviceLayoutNode*> gAll;
	static UIMain* gUIMain;
	static bool gInCallback;
	static int gBadID;

	Device* mDevice = nullptr;
	DeviceUI* mDeviceUI = nullptr;
};
