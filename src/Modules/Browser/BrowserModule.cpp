#include "Modules/Browser/BrowserModule.h"
#include "Util/Defines.h"

BrowserModule::BrowserModule(const InitParams& initParams)
	: Module(initParams)
{
	Defines::Register("BROWSER_LOADED", true);
}

bool BrowserModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "browser")
	{
		if (!bTest) *outNode = CreateBrowserNode(hNode, parentLayoutNode, init);
		return true;
	}

	return false;
}

void BrowserModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	Exec::RegisterBang("browser_loadurl", Static_Bang_LoadURL);
	Exec::RegisterBang("browser_unload", Static_Bang_Unload);
}

int BrowserModule::Static_Bang_LoadURL(const char* args, Exec::TStringArray* outStrings)
{
	ModuleRegistry::Static_FindRef<BrowserModule>().Bang_LoadURL(args);
	return 0;
}

int BrowserModule::Static_Bang_Unload(const char* args, Exec::TStringArray* outStrings)
{
	((BrowserModule&)ModuleRegistry::Static_FindRef<BrowserModule>()).Bang_Unload();
	return 0;
}
