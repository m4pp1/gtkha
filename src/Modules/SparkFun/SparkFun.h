#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/ChildProcess.h"

class MPDModule;

class SparkFunModule : public Module
{
public:
    SparkFunModule(const ConfigFile& config, MPDModule* mpd);
    virtual ~SparkFunModule();

    virtual void Tick();

private:
    ChildProcess mServer;
    MPDModule* mMPD;
};
