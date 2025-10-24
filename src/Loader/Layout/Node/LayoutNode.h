// LayoutNode baseclass: 
// - intention is to keep the base relatively simple
// - event handlers are not implemented at this level
//   so nodes which don't require interaction can derive directly from this
// - this also means it is not tied to a Message format
//   as DeviceMessage and UINodeMessage differ
// - simpler nodes have a 1:1 correlation between what you see in the yaml and the controls which are created,
//   whereas Device or [media]Chooser nodes compose the ui in code

#pragma once
#include "common.h"
#include "UI/UIControl.h"
#include "Util/Config/HNode.h"
#include "UI/UIMain.h"
#include "UI/UIFactory.h"
#include "Device/Refreshable.h"
#include "Device/Tickable.h"

class  RefreshHandler;
class  UIMain;

struct LayoutNodeInitData
{
	LayoutNodeInitData(RefreshHandler& refresh)
		: mRefresh(refresh)
	{
	}

	RefreshHandler& mRefresh;
};

class LayoutNode : public Refreshable, public Tickable
{
public:
	static void Static_SetUIMain(UIMain* uiMain);
	
	LayoutNode();
	virtual ~LayoutNode();

	template<typename T=LayoutNode>
	T* CreateChild(const HNode* hNodeChild, const LayoutNodeInitData& init)
	{
		T* lNodeChild = new T;
		if (lNodeChild->Load(hNodeChild, init))
		{
			if (lNodeChild->mIsTickable)
				lNodeChild->RegisterForTick(init.mRefresh, lNodeChild->GetUpdateFrequency());

			mChildNodes.push_back(lNodeChild);
			return lNodeChild;
		}
		else
		{
			delete lNodeChild;
			return nullptr;
		}
	}

	// largely legacy rtti
	// - UILayoutNode classes will use Reflectable, but we don't need that here
	static constexpr int Layout_NodeType = 'NODE';
	virtual int Layout_GetType() const { return Layout_NodeType; }

	// all config loading here, this makes construction failable
	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init);

	// once our entire LayoutNode hierachy has been created (ie. all mChildNodes[]),
	// recursively call this, to create and attach controls
	UIControl* VisitNodeAndCreateRoot(UIMain* uiMain, bool isRoot);

	float GetUpdateFrequency() const { return mUpdateFrequency; }

	// Refreshable
	virtual std::string Worker_DescribeRefreshable() const override;

	// Tickable
	virtual std::string Worker_DescribeTickable() const override { return Worker_DescribeRefreshable(); }

	// Utility
	LayoutNode* FindChildByAlias(const std::string& alias)
	{
		for(LayoutNode* child : mChildNodes)
			if (child->mAlias == alias)
				return child;
		return nullptr;
	}

protected:
	// create the main control
	// - all layout nodes need a root control
	//   each node's parent just has to deal with packing this single control (using our mPackingForParent)
	virtual UIControl* CreateRootControl(UIMain* uiMain) = 0;
	// UILayoutNode/UIDeviceNodes are slightly different: 
	// - their contents is not created from LayoutNodes
	// - they do still have a single RootControl (eg. a frame/hbox)
	// - but all their other controls can be conisdered supplemental (and are parented to the root)
	virtual bool CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls) { return false; }
	// containers are a bit fiddly to setup currently, as there aren't concrete types we can easily create on the stack
	// so we instead add these virtuals to handle this
	// only container types need implement these functions
	virtual UIContainer::Setup* Container_CreateSetup(UIMain* uiMain) { return nullptr; }
	virtual void Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) {}
	virtual void Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup) {}

	virtual void PostAttach() {}

	// frequency for Refreshable and Tick()
	float mUpdateFrequency;

	// tickable: cheaper version of 'refresh'
	// - only things which set mIsTickable before RegisterForTick() is called are registered
	// - tick frequency from mUpdateFrequency
	bool mIsTickable = false;

protected:
	friend class UINodeMessage;
	friend class UILayoutNode;
	friend class LinearLayoutNode;

	std::string mName; // this is deceptive: since this comes from the node type we serialized, this is actually the node *type*
	std::string mID;
	std::string mAlias;

	// see CreateRootControl() comment
	// #fill
	struct PackingForParentNode
	{
		bool mFill = false;
	} mPackingForParent;

	std::vector<LayoutNode*> mChildNodes;
	std::vector<UIControl*> mControls;

	static UIMain* gUIMain; // hack: ideally UIMain would be passed to things which need it
};

void LayoutLoad_Fail(const HNode* hNode);
