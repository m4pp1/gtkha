// main entry point

#pragma once
#include "common.h"

class  Device;
struct RefreshHandler;
struct DeviceRefreshable;
struct HNode;
class  SecretsReader;
class  ModulesReader;
class  TransientConfig;
struct UIControl;
class  UIMain;

// registration: modules
void AddModules(const ModulesReader& config, TransientConfig& transientConfig, const SecretsReader& secretsConfig);

// registration: sources
void AddSources(const SecretsReader& secretsConfig, const ModulesReader& modulesConfig);
void FreeSources();
void ListDevicesFromPopulate();

// layout proxy functions
void Main_UIInit(UIMain* uiMain);
void CreateDevicesAndUI(const char* DataPath, RefreshHandler& refresh);
UIControl* Main_Populate(UIMain* uiMain);
void Main_Tick();
void Main_FreeLayout();

// runtime resource creation of registered resources
bool IsBasicSourceName(const char* sourceName);
Device* CreateDevice(const HNode* deviceNode, RefreshHandler& refresh, float& outUpdateFrequency); // called internally
bool CreateRefreshableDevice(DeviceRefreshable* refreshable, const std::string& factoryName, const HNode* deviceNode, RefreshHandler& refresh);
