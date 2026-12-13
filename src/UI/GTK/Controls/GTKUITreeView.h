#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUITreeView : public GtkUIControl
{
public:
	GtkUITreeView(const GtkUIFactoryState& globals, const UITreeView& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* widget = gtk_tree_view_new();

		mWidget = widget;
	}

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UITreeView& treeView = UICast::ToTreeView(control);

		GtkUIControl::CopyNativeToUIControl(treeView);
	}
	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UITreeView& treeView = UICast::ToTreeView(control);

		GtkUIControl::CopyUIControlToNative(treeView);
	}
};
