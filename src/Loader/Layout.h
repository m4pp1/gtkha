#pragma once
#include "common.h"
#include <gtk/gtk.h>
#include "UI/GTK/GTKUIFactory.h"
#include "Util/Config/HNode.h"

class  Device;
class  LiveDevice;
class  RefreshHandler;
struct Sidebar;

struct LayoutNode
{
	struct InitData
	{
		InitData(RefreshHandler& refresh)
			: mRefresh(refresh)
		{
		}
	
		RefreshHandler& mRefresh;
	};
	
	LayoutNode(const HNode* hNode, const InitData& init)
	{
		if (hNode)
			mName = hNode->mName;
	}
	virtual ~LayoutNode()
	{
		for (LayoutNode* child : mChild)
			delete child;
	}

	template<typename T=LayoutNode>
	T* CreateChild(const HNode* hNodeChild, const InitData& init)
	{
		T* lNodeChild = new T(hNodeChild, init);
		if (lNodeChild->IsValid())
		{
			mChild.push_back(lNodeChild);
			return lNodeChild;
		}
		else
		{
			delete lNodeChild;
			return nullptr;
		}
	}

	void PopulateRecursive(GtkWidget* parent, GtkCssProvider* provider);

	static constexpr int Layout_NodeType = 'NODE';
	virtual int Layout_GetType() const { return Layout_NodeType; }

	virtual bool IsValid() const { return true; }

	// things we call on the parent
	virtual GtkWidget* PopulateNodeCustom(GtkUIFactoryState& globals) { return nullptr; }
	virtual GtkWidget* PopulateNodePreChildCustom(LayoutNode* child) { return nullptr; }
	// things a parent calls on its child nodes
	virtual bool CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls) { return false; } // TODO: should take baseclass UIFactory::State instead of derived GtkUIFactoryState
	virtual void PostAttach() {}

	std::string mName;

	std::vector<LayoutNode*> mChild;
};

struct StackLayoutNode : LayoutNode
{
	StackLayoutNode(const HNode* hNode, const InitData& init);
	~StackLayoutNode();

	static constexpr int Layout_NodeType = 'STAK';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual GtkWidget* PopulateNodeCustom(GtkUIFactoryState& globals) override;
	virtual GtkWidget* PopulateNodePreChildCustom(LayoutNode* child) override;

	struct PageData
	{
		std::string mPageName;
		std::string mPageIcon;
	};
	std::vector<PageData> mPageData;

	Sidebar* mSidebar = nullptr;
	GtkWidget* mStack = nullptr;
};

struct SeparatorLayoutNode : LayoutNode
{
	SeparatorLayoutNode(const HNode* hNode, const InitData& init) : LayoutNode(hNode, init) {}

	static constexpr int Layout_NodeType = 'SEPA';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual GtkWidget* PopulateNodeCustom(GtkUIFactoryState& globals) override;
};

struct GridLayoutNode : LayoutNode
{
	GridLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int Layout_NodeType = 'GRID';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual GtkWidget* PopulateNodeCustom(GtkUIFactoryState& globals) override;
};

struct GridColumnLayoutNode : LayoutNode
{
	GridColumnLayoutNode(const HNode* hNode, const InitData& init) : LayoutNode(hNode, init) {}

	static constexpr int Layout_NodeType = 'GCOL';
	virtual int Layout_GetType() const override { return Layout_NodeType; }
};

struct LinearLayoutNode : LayoutNode
{
	LinearLayoutNode(const HNode* hNode, const InitData& init);

	static constexpr int Layout_NodeType = 'LINE';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual GtkWidget* PopulateNodeCustom(GtkUIFactoryState& globals) override;

	GtkOrientation mOrientation = GTK_ORIENTATION_VERTICAL;
	bool mFill = true;
};

struct DeviceLayoutNode : LayoutNode
{
	DeviceLayoutNode(const HNode* hNode, const InitData& init);

	virtual bool IsValid() const override;
	virtual bool CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls) override;
	virtual void PostAttach() override;

	static constexpr int Layout_NodeType = 'DEVI';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	Device* mDevice = nullptr;
	LiveDevice* mLiveDevice = nullptr;
	static int gBadID;
};

class UIMain;
#if 0
struct ControlLayoutNode : LayoutNode
{
	ControlLayoutNode(const HNode* hNode, const InitData& init);
	~ControlLayoutNode();

	static void Static_Init(UIMain* uiMain);
	static const bool Static_IsValid(const HNode* hNode);

	static constexpr int Layout_NodeType = 'CTRL';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual GtkWidget* PopulateNodeCustom(GtkUIFactoryState& globals) override;

	static UIControl* Static_CreateControlFromName(const std::string& name, UIFactory* uiFactory);
	virtual bool CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls) override;
	virutal void PostAttach() override;

	// private:
	std::vector<std::string> mControlTypes;
	struct Control
	{
		// note: nature of Reflectable is that all offsets are stored relative to the 'this' pointer
		// so we need to make sure we don't just allocate with new, but with a buffer allocate
		struct MyReflectable : Reflectable
		{
			virtual THash GetType() const override
			{
				return mHash;
			}
	
			virtual void Reflect(Data& reflect) const override
			{
				reflect = *mDefs;
			}
	
			THash mHash = 'TEMP'; // TODO: this needs to be unique, as reflection data is looked up by this hash
			Reflectable::Data* mDefs;
		};

		~Control()
		{
			// remove bindings
			for(PropertyDef& def : mReflectDefs.mDefs)
			{
				PropertyData* data = mData->GetPropDataFor(def);
				PropertyBinding::Deleted(data);
			}

			// delete the reflectable, using the same mechanism we allocated it
			unsigned char* buffer = (unsigned char*)mData;
			delete[] buffer;
		}

		std::vector<const PropertyDef*> mReflectSrcDefs;
		Reflectable::Data mReflectDefs; // TODO: why is it called ::Data >_<
		MyReflectable* mData;

		std::vector<UIControl*> mUIControls;
	} mControl;

	static std::vector<Control*> gControls;
	static UIMain* gUIMain;

	static void Static_ControlCallback(void* param, UIControl* control);
	void ControlCallback(void* param, UIControl* control);
};
#elif 0
struct UINode;
struct UINodeLayoutNode : LayoutNode
{
	UINodeLayoutNode(const HNode* hNode, const InitData& init);
	~UINodeLayoutNode();

	static void Static_Init(UIMain* uiMain);
	static const bool Static_IsValid(const HNode* hNode);

	static constexpr int Layout_NodeType = 'UINO';
	virtual int Layout_GetType() const override { return Layout_NodeType; }	

	virtual bool CreateControls(GtkUIFactoryState& globals, std::vector<UIControl*>& outControls) override;
	virtual void PostAttach() override;

	static UIMain* gUIMain;
	UINode* mUINode;
};
#endif

void Layout_UIInit(UIMain* uiMain); // replaces direct call to UINodeLayoutNode::Static_Init()
void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init);
void Layout_Populate(GtkWidget* parent, GtkCssProvider* provider);
void Layout_Free();
