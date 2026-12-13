#pragma once
#include "common.h"
#include "Layout/Node/Container/ContainerLayoutNode.h"
#include "Util/Exec.h"

class StackContainerLayoutNode : public ContainerLayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, struct StackContainerLayoutNode* lNode, const LayoutNodeInitData& init);

	StackContainerLayoutNode();
	~StackContainerLayoutNode();
	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;

	static constexpr int Layout_NodeType = 'STAK';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	void SetPage(const char* args);
	void SetPageContainingLayoutNode(LayoutNode* searchNode);

	class PageChangedCallback
	{
	public:
		virtual void OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild) = 0;
	};
	void RegisterPageChangedCallback(PageChangedCallback* pageChangedCallback) { mPageChangedCallbacks.push_back(pageChangedCallback); }

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual UIContainer::Setup* Container_CreateSetup(UIMain* uiMain) override;
	virtual void Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup) override;
	
private:
	static void Static_Control_Callback(void* param, UIControl* control);
	void ProcessEvent(UIControl* control);

private:
	struct PageData
	{
		std::string mPageName;
		std::string mPageIcon;
		LayoutNode* mLayoutNode = nullptr;
	};
	std::vector<PageData> mPageData;
	bool mSnapTransition = false;

	std::vector<PageChangedCallback*> mPageChangedCallbacks;

	int mOldSelection = -1;
	int mSelection = -1;

	static StackContainerLayoutNode* gThis;
	static int Bang_SetPage(const char* args, Exec::TStringArray* outStrings)
	{
		if (gThis)
			gThis->SetPage(args);
		return 0;
	}
};
