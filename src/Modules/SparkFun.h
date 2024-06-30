#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/ChildProcess.h"

class MPD;

class SparkFunModule : public Module
{
public:
    SparkFunModule(const ConfigFile& config, MPD& mpd);
    virtual ~SparkFunModule();

    virtual void Tick();

private:
    ChildProcess mServer;
    MPD& mMPD;
};
