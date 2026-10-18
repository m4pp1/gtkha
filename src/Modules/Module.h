#pragma once
#include "common.h"
#include "Util/TypeID.h"
#include "Util/Config/SecretsReader.h"
#include "Util/Config/ModulesReader.h" // for ModuleSection
#include "Util/Config/TransientData.h"
#include "Util/Defines.h"
#include "Refresh/Tickable.h"

class  ConfigFile;
class  Source;

class  UIMain;
class  LayoutNode;
class  UILayoutNode;
struct LayoutNodeInitData;
struct HNode;
class  RefreshHandler;

typedef struct _GtkWindow GtkWindow;
typedef struct _GtkWidget GtkWidget;

struct InitMainWindowState
{
	UIMain* mUIMain;
	GtkWindow* mWindow;
	GtkWidget* mVBox;
	int mWidth, mHeight;
	bool mFullScreen;
};

struct KeyEvent
{
	unsigned char mKeyVal;
};

class Module : public Tickable
{
public:
	struct InitParams
	{
		InitParams(const ModulesReader& moduleReader, const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig, RefreshHandler& refreshHandler, const std::string& name)
			: mModuleReader(moduleReader)
			, mModuleConfig(moduleConfig)
			, mTransientConfig(transientConfig)
			, mSecretsConfig(secretsConfig)
			, mRefreshHandler(refreshHandler)
			, mName(name)
		{
		}

		const ModulesReader& mModuleReader;
		const ModuleSection& mModuleConfig;
		TransientConfig& mTransientConfig;
		const SecretsReader& mSecretsConfig;
		RefreshHandler& mRefreshHandler;
		const std::string& mName;
	};

	Module(const InitParams& initParams) : mName(initParams.mName) {}
	virtual ~Module() {}

	const std::string& GetName() const { return mName; }

	virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) {}
	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) {}
	virtual void DestroyMainWindow() {}
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) { return false; }
	virtual bool KeyPressed(const KeyEvent& keyEvent) { return false; }
	virtual void PauseToggled() {}
	virtual std::string Worker_DescribeTickable() const override { return mName; }

private:
	std::string mName;
};

// intention is you create a ModuleFactory derived global which implicitly auto-registers and implements Create
// probably we could do this via macros instead
struct ModuleFactory
{
	ModuleFactory(const char* name);
	virtual Module* Create(const Module::InitParams& initParams) = 0;
};
#define REGISTER_MODULE_FACTORY(NAME, REGISTER_AS_CLASS, ACTUAL_CLASS) \
	struct NAME##ModuleFactory : public ModuleFactory \
	{ \
		NAME##ModuleFactory() \
			: ModuleFactory(#NAME) \
		{ \
		} \
		virtual Module* Create(const Module::InitParams& initParams) \
		{ \
			Defines::Register(#REGISTER_AS_CLASS, true); \
			Defines::Register(#ACTUAL_CLASS, true); \
			return ModuleRegistry::Static_Add<REGISTER_AS_CLASS>(new ACTUAL_CLASS(initParams)); \
		} \
	} g##NAME##Factory;

// none of the search methods here are expected to be particularly fast; we only use them at startup
class ModuleRegistry
{
public:
	// should only be called via ModuleFactory
	static void Static_Register(const char* name, ModuleFactory* factory)
	{
		assert(gThis->mFactory.find(name) == gThis->mFactory.end());
		gThis->mFactory[name] = factory;
	}

	static void Static_Init();
	static void Static_Done();

	// called by AddModules(), executes the ModuleFactory's create function
	// which will call our Static_Add<T>()
	static Module* Static_Create(const char* name, const Module::InitParams& initParams)
	{
		TFactoryMap::iterator iter = gThis->mFactory.find(name);

		if (iter != gThis->mFactory.end())
		{
			ModuleFactory* factory = iter->second;
			Module* module = factory->Create(initParams);

			gThis->mConstructionOrder.push_back(module);

			return module;
		}

		return nullptr;
	}

	template<typename T>
	static T* Static_Add(T* module)
	{
		const int slot = getTypeID<T>();
		
		assert(gThis->mModules.find(slot) == gThis->mModules.end());
		gThis->mModules[slot] = module;
		
		return module; // return value is for convenience of current callers
	}

	template<typename T>
	static T* Static_Find()
	{
		const int slot = getTypeID<T>();
		TModuleMap::iterator iter = gThis->mModules.find(slot);
		if (iter != gThis->mModules.end())
			return static_cast<T*>(iter->second);

		return nullptr;
	}

	template<typename T>
	static T& Static_FindRef()
	{
		T* ret = Static_Find<T>();
		// StaticFind() doesn't assert by default (so it can be failable)
		// and if we want to call this from a ctor: 
		// - we can't easily assert 
		// - null derefs look clunky to me under gdb
		assert(ret);
		return *ret;
	}

	static bool Static_IsModuleCreated(const char* name)
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			if (pair.second->GetName() == name)
				return true;
		return false;
	}

	/*static void Static_Tick()
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			pair.second->Tick();
	}*/

	static void Static_AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			pair.second->AddSources(secretsConfig, sources);
	}

	static void Static_InitMainWindow(const InitMainWindowState& initMainWindowState)
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			pair.second->InitMainWindow(initMainWindowState);
	}

	static void Static_DestroyMainWindow()
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			pair.second->DestroyMainWindow();
	}

	static bool Static_CreateFromNodeFactory(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			if (pair.second->CreateUINode(hNode, parentLayoutNode, init, bTest, outNode))
				return true;
		return false;
	}

	static void Static_UnregisterForTick()
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			pair.second->UnregisterForTick();
	}

	static bool Static_KeyPressed(const KeyEvent& keyEvent)
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			if (pair.second->KeyPressed(keyEvent))
				return true;

		return false;
	}

	static void Static_PauseToggled()
	{
		for(std::pair<int, Module*> pair : gThis->mModules)
			pair.second->PauseToggled();
	}

private:
	static ModuleRegistry* gThis;

	typedef std::map<std::string, ModuleFactory*> TFactoryMap;
	TFactoryMap mFactory;

	typedef std::map<int, Module*> TModuleMap;
	TModuleMap mModules;

	std::vector<Module*> mConstructionOrder;
};

void Modules_Init(const ModulesReader& config, TransientConfig& transientConfig, const SecretsReader& secretsConfig, RefreshHandler& refreshHandler);
