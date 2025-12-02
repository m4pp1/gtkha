#include "Modules/Browser/WebKit/WebKitBrowserModule.h"
#include "Modules/Browser/WebKit/WebKitUILayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Loader/Layout/Layout.h"
//#include <gdk/gdkkeysyms.h> // TODO: de-filth

REGISTER_MODULE_FACTORY(WebKitBrowser, BrowserModule, WebKitBrowserModule);

WebKitBrowserModule::WebKitBrowserModule(const InitParams& initParams)
	: BrowserModule(initParams)
{
	RegisterForTick(initParams.mRefreshHandler);
}

void WebKitBrowserModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	BrowserModule::InitMainWindow(initMainWindowState);

	mHostLayoutNode = (WebKitUILayoutNode*)Layout_Search("browserhost");
	assert(mHostLayoutNode);
}

void WebKitBrowserModule::PauseToggled()
{
#if 0 // retained for posterity (testing mynoise.net bt pause), but abandoned (as webkit audio hijacks bt pause)
	static bool paused = false;
	printf("sending %c\n", (paused == false) ? 'Z' : 'R');
	mHostLayoutNode->SendKey((paused == false) ? GDK_KEY_Z : GDK_KEY_R);
	paused = !paused;
#endif	
}

UILayoutNode* WebKitBrowserModule::CreateBrowserNode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init)
{
	return parentLayoutNode->CreateChild<WebKitUILayoutNode>(hNode, init);
}

void WebKitBrowserModule::Bang_LoadURL(const char* args)
{
	mHostLayoutNode->LoadURL(args);
}

void WebKitBrowserModule::Bang_Unload()
{
	mHostLayoutNode->Unload();
}
