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

void AddModules(const ModulesReader& config, TransientConfig& transientConfig);
void AddSources(const SecretsReader& secretsConfig, const ModulesReader& modulesConfig);
bool IsBasicSourceName(const char* sourceName);
void CreateDevicesAndUI(const char* DataPath, RefreshHandler& refresh);
Device* CreateDevice(const HNode* deviceNode, RefreshHandler& refresh); // called internally
bool CreateRefreshableDevice(Refreshable* refreshable, const std::string& factoryName, const HNode* deviceNode, RefreshHandler& refresh);
UIControl* Main_Populate(UIMain* uiMain);
void Main_FreeLayout();
void FreeSources();

void ListDevicesFromPopulate();
