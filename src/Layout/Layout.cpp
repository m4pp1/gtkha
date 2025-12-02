#include "Layout/Layout.h"
#include "Layout/Yaml/LoadYaml.h"
#include "Layout/Node/Container/LinearContainerLayoutNode.h"
#include "Modules/Module.h"
#include "UI/UIMain.h"

LayoutNode* gRoot;

void Layout_UIInit(UIMain* uiMain)
{
	LayoutNode::Static_SetUIMain(uiMain);
}

static void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNodeInitData& init)
{
	gRoot = lNode;

	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (ContainerLayoutNode::Static_CreateChild(hNodeChild, lNode, init, false, nullptr))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

static void PruneLayout(HNode* node)
{
	std::vector<HNode*>::iterator childIter = node->mChildren.begin();
	while(childIter != node->mChildren.end())
	{
		HNode* child = *childIter;
		bool removeChild = false;

		if (const char* moduleName = child->GetValue(".ifModule"))
		{
			if (!ModuleRegistry::Static_IsModuleCreated(moduleName))
				removeChild = true;
		}
		
		if (const char* define = child->GetValue(".ifDef"))
			removeChild = (Defines::IfDef(define) == false);
		
		if (const char* flag = child->GetValue(".if"))
		{
			if (!strcasecmp(flag, "true"))
				;
			else
				removeChild = true;
		}

		if (removeChild)
		{
			childIter = node->mChildren.erase(childIter);
			delete child;
		}
		else
		{
			PruneLayout(child);
			++childIter;
		}
	}
}

void Layout_Load(const char* DataPath, RefreshHandler& refresh)
{
	// load HNode hierarchy from .yaml
	const HNode* rootNode = LoadAllLayout(DataPath);
	assertm(rootNode, "no root node. missing layout yaml?\n"); // see build.sh

	// prune based on conditional nodes
	PruneLayout((HNode*)rootNode);

	// create LayoutNode hierachy from HNode hierarchy
	// - recursively calls functions to simulate a schema
	LayoutNodeInitData init(refresh);

	HNode dummy;
	dummy.mName = "root";
	dummy.AddKeyValue("orient", "vertical");
	dummy.AddKeyValue("spacing", "3");
	//dummy.AddKeyValue("fill", "0");
	LinearContainerLayoutNode* lNode = new LinearContainerLayoutNode();
	bool ok = lNode->Load(&dummy, init);
	assert(ok);

	Layout_Init(rootNode, lNode, init);

	// delete HNode hierarchy
	// - probably should be a better way to manage this
	// - we can't kill it when the loader goes out of scope
	delete rootNode;
}

UIControl* Layout_Populate(UIMain* uiMain)
{
	return gRoot->VisitNodeAndCreateRoot(uiMain, true);
}

void Layout_PostAttach()
{
	gRoot->RecursivePostAttach();
}

LayoutNode* Layout_Search(const std::string& alias)
{
	return gRoot->FindChildByAlias(alias);
}

void Layout_Tick()
{
	// currently a legacy concept, since LayoutNode's are Tickable and can RegisterForTick() if they need to
}

void Layout_Free()
{
	delete gRoot;
	gRoot = nullptr;
}
