#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/ChildProcess.h"

class SparkFunModule : public Module
{
public:
    SparkFunModule(const ConfigFile& config);
    virtual ~SparkFunModule();

    virtual void Tick();

private:
    ChildProcess mServer;
};
