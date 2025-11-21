#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"
#include "UI/UIControl.h"

class  UIMain;

void Layout_UIInit(UIMain* uiMain);

// phase 1: create tree of 'LayoutNode's from 'HNode's. recursively calls functions to simulate a schema
void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNodeInitData& init);

// phase 2: traverse tree, populating each LayoutNode with 'UIControl's
UIControl* Layout_Populate(UIMain* uiMain);

// phase 3: now the entire hierarchy has been constructed and attached..
void Layout_PostAttach();

LayoutNode* Layout_Search(const std::string& alias);

void Layout_Tick();

void Layout_Free();
