#pragma once
#include "common.h"
#include "Util/TypeID.h"

class ConfigFile;
class Source;
typedef struct _GtkWindow GtkWindow;

class Module
{
public:
    Module(const ConfigFile& config) {}
    virtual ~Module() {}

    virtual void AddSources(const ConfigFile& config, std::vector<Source*>& sources) {}
    virtual void InitMainWindow(GtkWindow* window) {}
    virtual void Tick() {}
    virtual void PauseToggled() {}
};

// none of the search methods here are expected to be particularly fast; we only use them at startup
class ModuleRegistry
{
public:
    static void Static_Init();
    static void Static_Done();

    template<typename T>
    static void Static_Add(T* module)
    {
        const int slot = getTypeID<T>();
        
        assert(mModules.find(slot) == mModules.end());
        mModules[slot] = module;
    }

    template<typename T>
    static T* Static_Find()
    {
        const int slot = getTypeID<T>();
        TModuleMap::iterator iter = mModules.find(slot);
        if (iter != mModules.end())
            return static_cast<T*>(iter->second);

        return nullptr;
    }

    static void Static_Tick()
    {
        for(std::pair<int, Module*> pair : mModules)
            pair.second->Tick();
    }

    static void Static_AddSources(const ConfigFile& config, std::vector<Source*>& sources)
    {
        for(std::pair<int, Module*> pair : mModules)
            pair.second->AddSources(config, sources);
    }

    static void Static_InitMainWindow(GtkWindow* window)
    {
        for(std::pair<int, Module*> pair : mModules)
            pair.second->InitMainWindow(window);
    }

    static void Static_PauseToggled()
    {
        for(std::pair<int, Module*> pair : mModules)
            pair.second->PauseToggled();
    }

private:
    typedef std::map<int, Module*> TModuleMap;
    static TModuleMap mModules;
};
