#include "Modules/Browser/WebKit/WebKitBrowserModule.h"
#include "Modules/Browser/WebKit/WebKitUILayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Loader/Main.h"

REGISTER_MODULE_FACTORY(WebKitBrowser, BrowserModule, WebKitBrowserModule);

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
