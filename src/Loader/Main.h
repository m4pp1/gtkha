// main entry point

#pragma once
#include "common.h"

class  Device;
struct RefreshHandler;
struct Refreshable;
struct HNode;
class  SecretsReader;
class  ModulesReader;
class  TransientConfig;
struct UIControl;
class  UIMain;
class  LayoutNode;

// registration: modules
void AddModules(const ModulesReader& config, TransientConfig& transientConfig, const SecretsReader& secretsConfig, RefreshHandler& refreshHandler);

// registration: sources
void AddSources(const SecretsReader& secretsConfig, const ModulesReader& modulesConfig);
void FreeSources();
void ListDevicesFromPopulate();

// layout proxy functions
void Main_UIInit(UIMain* uiMain);
void CreateDevicesAndUI(const char* DataPath, RefreshHandler& refresh);
UIControl* Main_Populate(UIMain* uiMain);
void Main_PostAttach();
LayoutNode* Main_Search(const std::string& alias);
void Main_Tick();
void Main_FreeLayout();

// runtime resource creation of registered resources
bool IsBasicSourceName(const char* sourceName);
Device* CreateRefreshableDevice(Refreshable* refreshable, const std::string& factoryName, const HNode* deviceNode, RefreshHandler& refresh, const float forcedUpdateFrequency = 0.0f);
