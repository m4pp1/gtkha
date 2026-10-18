#include "Modules/Browser/BrowserModule.h"
#include "Layout/Node/Container/StackContainerLayoutNode.h"
#include "Util/URLDecode.h"
#include "Layout/Node/UI/UILayoutNode.h" // so we can cast UILayoutNode down to LayoutNode
#include "Layout/Layout.h"

BrowserModule::BrowserModule(const InitParams& initParams)
	: Module(initParams)
{
	if ((mWebServer = ModuleRegistry::Static_Find<WebServerModule>()) != nullptr)
		mWebServer->RegisterHook(this);
}

BrowserModule::~BrowserModule()
{
	mWebServer->UnregisterHook(this);
}

bool BrowserModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "browser")
	{
		if (!bTest)
		{
			mBrowserNode = CreateBrowserNode(hNode, parentLayoutNode, init);
			*outNode = mBrowserNode;
		}
		return true;
	}

	return false;
}

void BrowserModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	mStackLayoutNode = (StackContainerLayoutNode*)Layout_Search("stack");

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

std::string BrowserModule::Inject() const
{
	std::string html;

	html = "BrowserModule: ";
	html += "open: ";

	html += "<form name='input' action='/open' method='get' style='display: inline'>\n"; // target='_blank' to open new page
	html += "  <input type='text' value='" + mLastWebHookURL + "' name='data' size='30' />\n";
	html += "  <input type='submit' value='Submit' />\n";
	html += "</form>\n";

	html += "<br>\n";

	return html;
}

bool BrowserModule::Respond(const char* url)
{
	const char* urlHead = "open?data=";
	if (!strncmp(url, urlHead, strlen(urlHead)))
	{
		char* data = (char*)url + strlen(urlHead);
		if (*data && URLDecodeInplace(data))
		{
			printf("opening %s\n", data);

			const char* httpPrefix = "http://";
			const char* httpsPrefix = "https://";

			std::string qualifiedUrl = data;
			if (strncmp(data, httpPrefix, strlen(httpPrefix)) && 
				strncmp(data, httpsPrefix, strlen(httpsPrefix)))
			{
				qualifiedUrl = std::string(httpsPrefix) + data;
			}

			Bang_LoadURL(qualifiedUrl.c_str());

			assert(mStackLayoutNode);
			assert(mBrowserNode);
			mStackLayoutNode->SetPageContainingLayoutNode(mBrowserNode);

			mLastWebHookURL = data;
		}
		else
			printf("null or url decode failed: %s\n", data);

		return true;
	}

	return false;
}
