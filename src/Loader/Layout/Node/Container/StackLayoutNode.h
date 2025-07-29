#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"
#include "Util/Exec.h"

class StackLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, struct StackLayoutNode* lNode, const LayoutNodeInitData& init);

	StackLayoutNode();
	~StackLayoutNode();

	static constexpr int Layout_NodeType = 'STAK';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual UIContainer::Setup* Container_CreateSetup(UIMain* uiMain) override;
	virtual void Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup) override;
	
private:
	struct PageData
	{
		std::string mPageName;
		std::string mPageIcon;
	};
	std::vector<PageData> mPageData;

	static StackLayoutNode* gThis;
	static int Bang_SetPage(const char* args, Exec::TStringArray* outStrings)
	{
		if (gThis)
			gThis->SetPage(args);
		return 0;
	}
	void SetPage(const char* args);
};
