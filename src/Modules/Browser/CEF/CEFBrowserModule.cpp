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
	delete mChildProcess;
	mChildProcess = nullptr;
}

UILayoutNode* CEFBrowserModule::CreateBrowserNode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init)
{
	return parentLayoutNode->CreateChild<CEFBrowserUILayoutNode>(hNode, init);
}

void CEFBrowserModule::Bang_LoadURL(const char* args)
{
	printf("loadurl\n");

	std::vector<const char*> messages;
	std::string cmd("load ");
	cmd.append(args);

	messages.push_back(cmd.c_str());
	client_send(messages);
}

void CEFBrowserModule::OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild)
{
	printf("CEFBrowserModule::OnPageChanged()\n");

	assert(oldChild != newChild);

	if (newChild && newChild->ContainsChild(mHostLayoutNode))
	{
		printf("CEFBrowserModule show\n");

		if (!client_server_exists())
		{
			printf("starting server\n");

			const char* args[] = 
			{
				mExecutablePath.c_str(),
				nullptr
			};
			mChildProcess = new ChildProcess(args, nullptr);
			mWaitingForServer = true;
		}
		else
		{
			std::vector<const char*> messages;
			messages.push_back("show");
			client_send(messages);
		}

	}
	else if (oldChild && oldChild->ContainsChild(mHostLayoutNode))
	{
		printf("CEFBrowserModule hide\n");

		std::vector<const char*> messages;
		messages.push_back("hide");
		client_send(messages);
	}
}

void CEFBrowserModule::PauseToggled()
{
	printf("CEFBrowserModule::PauseToggled()\n");

	std::vector<const char*> messages;
	messages.push_back("pause");
	client_send(messages);
}
