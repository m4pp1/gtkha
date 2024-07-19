#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/ChildProcess.h"
#include "Util/Exec.h" // Exec::TStringArray

class MPDModule;

class SparkFunModule : public Module
{
public:
    SparkFunModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
    virtual ~SparkFunModule();

    virtual void Tick() override;

private:
    static int Bang_GetLum(const char* args, Exec::TStringArray* outStrings);
    static int Bang_SetLum(const char* args, Exec::TStringArray* outStrings);

private:
    ChildProcess mServer;
    TransientConfig& mTransientConfig;
    MPDModule* mMPD;

    static float gLum;
    static bool  gLumDirty;
};
