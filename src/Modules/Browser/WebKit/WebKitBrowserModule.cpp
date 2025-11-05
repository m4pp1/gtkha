#include "Modules/Browser/WebKit/WebKitBrowserModule.h"
#include "Modules/Browser/WebKit/WebKitUILayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Loader/Main.h"
#include "Util/Defines.h"

REGISTER_MODULE_FACTORY(WebKitBrowser, BrowserModule, WebKitBrowserModule);

REGISTER_DEFINE(USE_WEBKIT)

WebKitBrowserModule::WebKitBrowserModule(const InitParams& initParams)
	: BrowserModule(initParams)
{
	RegisterForTick(initParams.mRefreshHandler);
}

void WebKitBrowserModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	BrowserModule::InitMainWindow(initMainWindowState);

	mHostLayoutNode = (WebKitUILayoutNode*)Main_Search("browserhost");
}

UILayoutNode* WebKitBrowserModule::CreateBrowserNode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init)
{
	return parentLayoutNode->CreateChild<WebKitUILayoutNode>(hNode, init);
}

void WebKitBrowserModule::Bang_LoadURL(const char* args)
{
	mHostLayoutNode->LoadURL(args);
}
