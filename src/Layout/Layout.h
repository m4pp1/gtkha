#pragma once
#include "common.h"
#include "Layout/Node/LayoutNode.h"
#include "UI/UIControl.h"

class  UIMain;

void Layout_UIInit(UIMain* uiMain);

// phase 1: yaml -> LayoutNode hierarchy
void Layout_Load(const char* DataPath, RefreshHandler& refresh);

// phase 2: traverse tree, populating each LayoutNode with 'UIControl's
UIControl* Layout_Populate(UIMain* uiMain);

// phase 3: now the entire hierarchy has been constructed and attached..
void Layout_PostAttach();

// utility function
LayoutNode* Layout_Search(const std::string& alias);

void Layout_Tick();

void Layout_Free();
