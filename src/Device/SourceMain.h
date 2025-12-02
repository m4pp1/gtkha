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

// registration: sources
void AddSources(const SecretsReader& secretsConfig, const ModulesReader& modulesConfig);
void FreeSources();
void ListDevicesFromPopulate();

// runtime resource creation of registered resources
bool IsBasicSourceName(const char* sourceName);
Device* CreateRefreshableDevice(Refreshable* refreshable, const std::string& factoryName, const HNode* deviceNode, RefreshHandler& refresh, const float forcedUpdateFrequency = 0.0f);
