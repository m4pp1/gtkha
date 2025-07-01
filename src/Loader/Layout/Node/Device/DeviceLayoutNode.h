// hopefully intermediate implementation to phase out LiveDevice
//
// - it still supports the original DeviceUI/Device/[Source|Reader] setup,
//   and by necessity uses DeviceMessage (not UINodeMessage)
// - but the intention is we migrate towards UINode classes
//   - BasicDeviceUILayoutNode can handle all Sources which use BasicDevice
//     (eg. hue - script or native, alsa, mpdvolume)
//     assumeing we're keeping them
//   - UINode based rewrites of things which really only used the Factory model
//     just because that's all i had and they don't necessarily lend themselves
//     towards factory implemenations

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
