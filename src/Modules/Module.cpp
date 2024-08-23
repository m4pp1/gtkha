#include "Modules/Module.h"

ModuleRegistry* ModuleRegistry::gThis = nullptr;

ModuleFactory::ModuleFactory(const char* name)
{
    ModuleRegistry::Static_Init();
    ModuleRegistry::Static_Register(name, this);
}

void ModuleRegistry::Static_Init()
{
    if (gThis == nullptr)
        gThis = new ModuleRegistry;
}

void ModuleRegistry::Static_Done()
{
    if (gThis)
    {
        for(std::pair<int, Module*> pair : gThis->mModules)
            delete pair.second;

        gThis->mModules.clear();

        delete gThis;
        gThis = nullptr;
    }
}
