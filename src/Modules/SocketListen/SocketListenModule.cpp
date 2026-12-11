#include "Modules/SocketListen/SocketListenModule.h"
#include "Util/Config/ConfigFile.h"
#include "Util/ListenServer.h"
#include "Util/Exec.h"

REGISTER_MODULE_FACTORY(SocketListen, SocketListenModule, SocketListenModule);

class ListenServer : public ManualPollListenServer
{
public:
	ListenServer(const std::string& name, const std::string& cmd, int port)
		: ManualPollListenServer(name.c_str())
		, mCmd(cmd)
		, mPort(port)
	{
	}

	bool ListenOnPort()
	{
		bool ok = Listen(mPort);
		assertm(ok, "SocketListenModule: ListenOnPort() for port %d failed", mPort);
		return ok;
	}

protected:
	virtual void HandleAccept(int socket) override
	{
		Exec::Run(mCmd.c_str(), true, nullptr);
	}

private:
	std::string mCmd;
	int mPort;
};

SocketListenModule::SocketListenModule(const InitParams& initParams)
	: Module(initParams)
{
	for(const ConfigFileKeyValue& keyValue : initParams.mModuleConfig.m_keys)
	{
		int port = atoi(keyValue.m_key.c_str());
		const std::string& cmd = keyValue.m_value;

		std::string name = "SocketListen:" + std::to_string(port);

		mListens.push_back(new ListenServer(name, cmd, port));
	}

	static constexpr float UpdateFrequency = 0.1f; // SparkFun_UpdateFrequency
	RegisterForTick(initParams.mRefreshHandler, UpdateFrequency);
}

SocketListenModule::~SocketListenModule()
{
	for(ListenServer* listen : mListens)
		delete listen;

	mListens.clear();
}

void SocketListenModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	for(ListenServer* listen : mListens)
	{
		bool ok = listen->ListenOnPort();
	}
}

void SocketListenModule::Main_Tick(float dt)
{
	for(ListenServer* listen : mListens)
		listen->ManualTick();
}
