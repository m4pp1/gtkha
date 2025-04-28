#pragma once
#include "common.h"

class  Device;
struct RefreshHandler;
struct HNode;
class  SecretsReader;
class  ModulesReader;

void AddSources(const SecretsReader& secretsConfig, const ModulesReader& modulesConfig);
void FreeSources();
void ListDevicesFromPopulate();

Device* CreateDevice(const HNode* deviceNode, RefreshHandler& refresh);
