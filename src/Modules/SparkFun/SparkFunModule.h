#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/ChildProcess.h"

class MPDModule;

class SparkFunModule : public Module
{
public:
    SparkFunModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
    virtual ~SparkFunModule();

    virtual void Tick() override;

private:
    ChildProcess mServer;
    MPDModule* mMPD;
};
