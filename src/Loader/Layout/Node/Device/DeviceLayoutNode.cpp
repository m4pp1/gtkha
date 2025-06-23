#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Loader/Main.h"
#include "Device/Live/LiveDevice.h"
#include "Device/BaseClasses/Device.h"

int DeviceLayoutNode::gBadID = 0;

void DeviceLayoutNode::Static_LayoutLoad(const HNode* hNode, DeviceLayoutNode* lNode, const LayoutNode::InitData& init)
{
	if (lNode)
		;
	else
		LayoutLoad_Fail(hNode);
}

DeviceLayoutNode::DeviceLayoutNode(const HNode* hNode, const InitData& init)
	: LayoutNode(hNode, init)
{
	if (Device* device = CreateDevice(hNode, init.mRefresh))
	{
		std::string path = hNode->GetFullPath() + "=" + device->mIniID;

		mDevice = device;

		int badID = gBadID++;
		printf("adding device with id %s (%d)\n", device->mIniID.c_str(), badID);
		device->mIDInt = badID;
		
		mLiveDevice = LiveDevice::Static_AddUninitDevice(
			device, 
			std::string(device->mName.mText),
			path);
		assert(mLiveDevice);
	}
}

DeviceLayoutNode::~DeviceLayoutNode()
{
	delete mLiveDevice;
	// mLiveDevice deletes mDevice itself
}

bool DeviceLayoutNode::IsValid() const
{
	return mDevice && mLiveDevice;
}

// cloned from same UILayoutNode method. see there as we inherit all its issues
UIControl* DeviceLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateBoxContainer(EOrientation::Horizontal);
}

bool DeviceLayoutNode::CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls)
{
	bool shouldFillParent;
	mLiveDevice->CreateUI(outControls, shouldFillParent);
	mPackingForParent.mFill = shouldFillParent;

	// clunky dupe of code in LinearLayoutNode::Container_AddChild()
	bool packExpand = false;
	bool packFill = false;
	int packPadding = 0;//5; // previously we used grid, which assumed spacing 0
	if (shouldFillParent)
		packExpand = packFill = true;

	// since we're not a container type (we don't implement Container_CreateSetup()), 
	// it actually doesn't matter what we return here anyway

	// but we do still need to make sure that
	// - outControls[] are all added as children of the root
	UIBoxContainer::Setup setup;
	for(UIControl* control : outControls)
		if (uiMain->ControlNeedsContainerAdd(control))
			setup.AddChild(control, packExpand, packFill, packPadding);
	// - we call ApplyLayout() on the root
	std::vector<UIControl*> rootControls;
	assert(mControls.size() == 1); // since DeviceUI maintains its own controls array, this should just contain the root control
	rootControls.push_back(mControls[0]);
	uiMain->ApplyLayout(rootControls);

	// apply container packing
	UIBoxContainer* boxContainer = (UIBoxContainer*)mControls[0];
	uiMain->GetFactory()->ContainerApply(*boxContainer, setup);

	return true;
}

void DeviceLayoutNode::PostAttach()
{
	mLiveDevice->PostAttach();
}
