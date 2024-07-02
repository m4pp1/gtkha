#include "Modules/Module.h"

ModuleRegistry::TModuleMap ModuleRegistry::mModules;

void ModuleRegistry::Static_Init()
{
}

void ModuleRegistry::Static_Done()
{
    for(std::pair<int, Module*> pair : mModules)
        delete pair.second;

    mModules.clear();
}
