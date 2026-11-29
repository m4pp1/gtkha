#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/Exec.h"

class KeepModule : public Module
{
public:
	KeepModule(const InitParams& initParams);

private:
	std::string mEMail;
	std::string mMasterToken;
};
