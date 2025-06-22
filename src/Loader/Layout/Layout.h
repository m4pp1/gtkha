#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"
#include "UI/UIControl.h"

class  UIMain;

void Layout_UIInit(UIMain* uiMain); // replaces direct call to UINodeLayoutNode::Static_Init()
void Layout_Init(const HNode* hNode, LayoutNode* lNode, const LayoutNode::InitData& init);
UIControl* Layout_Populate(UIMain* uiMain);
void Layout_Free();
