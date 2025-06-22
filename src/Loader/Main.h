#pragma once
#include "common.h"
#include <gtk/gtk.h>

class  Device;
struct RefreshHandler;
struct Refreshable;
struct HNode;
class  SecretsReader;
class  ModulesReader;
class  TransientConfig;
struct UIControl;

void AddModules(const ModulesReader& config, TransientConfig& transientConfig);
void AddSources(const SecretsReader& secretsConfig, const ModulesReader& modulesConfig);
void CreateDevicesAndUI(const char* DataPath, RefreshHandler& refresh);
Device* CreateDevice(const HNode* deviceNode, RefreshHandler& refresh); // called internally
bool CreateRefreshableDevice(Refreshable* refreshable, const std::string& factoryName, const HNode* deviceNode, RefreshHandler& refresh);
UIControl* Main_Populate(GtkCssProvider* provider);
void Main_FreeLayout();
void FreeSources();

void ListDevicesFromPopulate();
