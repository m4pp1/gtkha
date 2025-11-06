#include "Modules/Browser/CEF/CEFBrowserModule.h"
#include "Modules/Browser/CEF/CEFBrowserUILayoutNode.h"
#include "Modules/Browser/CEF/CEFConnect.h"
#include "Loader/Main.h"
#include "Util/Defines.h"
#include "Util/ChildProcess.h"
#include "Util/Config/ConfigFile.h"

REGISTER_MODULE_FACTORY(CEFBrowser, BrowserModule, CEFBrowserModule);

REGISTER_DEFINE(USE_CEF)

CEFBrowserModule::CEFBrowserModule(const InitParams& initParams)
	: BrowserModule(initParams)
{
	mExecutablePath = initParams.mModuleConfig.GetMandatoryValue("path");

	RegisterForTick(initParams.mRefreshHandler);
}

void CEFBrowserModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	BrowserModule::InitMainWindow(initMainWindowState);

	mUIMain = initMainWindowState.mUIMain;
	mWindow = initMainWindowState.mWindow;

	mStackLayoutNode = (StackLayoutNode*)Main_Search("stack");
	mStackLayoutNode->RegisterPageChangedCallback(this);
	mHostLayoutNode = Main_Search("browserhost");
	printf("%p, %p\n", mStackLayoutNode, mHostLayoutNode);

	Exec::RegisterBang("browser_unload", Static_Bang_Unload);
}

void CEFBrowserModule::Main_Tick()
{
	if (mWaitingForServer)
	{
		printf("CEFBrowserModule: waiting for server to start\n");
		if (client_server_exists())
		{
			mUIMain->SetFocus(mWindow);
			mWaitingForServer = false;
		}
	}
}

void CEFBrowserModule::DestroyMainWindow()
{
	Unload();
}

int CEFBrowserModule::Static_Bang_Unload(const char* args, Exec::TStringArray* outStrings)
{
	((CEFBrowserModule&)ModuleRegistry::Static_FindRef<BrowserModule>()).Unload();
	return 0;
}

void CEFBrowserModule::Unload()
{
	printf("CEFBrowserModule unload\n");

	delete mChildProcess;
	mChildProcess = nullptr;
}

UILayoutNode* CEFBrowserModule::CreateBrowserNode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init)
{
	return parentLayoutNode->CreateChild<CEFBrowserUILayoutNode>(hNode, init);
}

void CEFBrowserModule::Bang_LoadURL(const char* url)
{
	if (mChildProcess)
	{
		printf("CEFBrowserModule loadurl\n");

		std::string cmd("load ");
		cmd.append(url);

		Send(cmd);
	}
	else
	{
		printf("CEFBrowserModule starting server with url\n");

		std::string urlParam = "--url=";
		urlParam.append(url);

		const char* args[] = 
		{
			mExecutablePath.c_str(),
			urlParam.c_str(),
			nullptr
		};
		mChildProcess = new ChildProcess(args, nullptr);
		mWaitingForServer = true;
	}
}

void CEFBrowserModule::OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild)
{
	if (mChildProcess)
	{
		printf("CEFBrowserModule OnPageChanged()\n");

		assert(oldChild != newChild);

		if (newChild && newChild->ContainsChild(mHostLayoutNode))
		{
			printf("CEFBrowserModule show\n");
			Send("show");
		}
		else if (oldChild && oldChild->ContainsChild(mHostLayoutNode))
		{
			printf("CEFBrowserModule hide\n");
			Send("hide");
		}
	}
}

void CEFBrowserModule::PauseToggled()
{
	if (mChildProcess)
	{
		printf("CEFBrowserModule PauseToggled()\n");

		Send("pause");
	}
}

void CEFBrowserModule::Send(const std::string& text)
{
	if (!mChildProcess->IsRunning())
	{
		// mitigation for task died or was manually closed
		// - i don't attempt to restart it
		// - but at least clear the pointer so the next click works
		printf("CEFBrowserModule child process no longer running, explicitly freeing\n");
		Unload();
	}
	else
	{
		std::vector<const char*> messages;
		messages.push_back(text.c_str());
		bool ok = client_send(messages);

		if (!ok)
			printf("CEFBrowserModule send failed\n");
	}
}
