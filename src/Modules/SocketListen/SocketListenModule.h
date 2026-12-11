#pragma once
#include "common.h"
#include "Modules/Module.h"

class SocketListenModule : public Module
{
public:
	SocketListenModule(const InitParams& initParams);
	virtual ~SocketListenModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void Main_Tick(float dt) override;

private:
	std::vector<class ListenServer*> mListens;
};
