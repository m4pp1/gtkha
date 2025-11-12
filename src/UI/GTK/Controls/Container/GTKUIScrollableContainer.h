#pragma once
#include "UI/GTK/Controls/Container/GTKUIContainer.h"

class GtkUIScrollableContainer : public GtkUIContainer
{
public:
	GtkUIScrollableContainer(const GtkUIFactoryState& globals, const UIScrollableContainer& uiState)
		: GtkUIContainer(globals, uiState)
	{
		GtkWidget* widget = gtk_scrolled_window_new(nullptr, nullptr);

		mWidget = widget;
	}

	void ContainerApply(const UIControl& uiControl, const UIScrollableContainer::Setup& setup)
	{
		const UIScrollableContainer& uiState = (const UIScrollableContainer&)uiControl;
		//GtkFrame* parentWidget = GTK_FRAME(mWidget);

		gtk_scrolled_window_set_policy(
			GTK_SCROLLED_WINDOW(mWidget),
			setup.mHScroll ? GTK_POLICY_AUTOMATIC : GTK_POLICY_NEVER,
			setup.mVScroll ? GTK_POLICY_AUTOMATIC : GTK_POLICY_NEVER);

		// https://docs.gtk.org/gtk3/class.ScrolledWindow.html
		// - "GtkScrolledWindow is a container that accepts a single child..."
		// - fail early, instead of with the confusing: 
		//   gtk_scrolled_window_add: assertion 'child_widget == NULL' failed
		// - zero children is actually acceptable, but likely it won't consume any area
		//   so probably also isn't what you want
		assert(setup.mChildren.size() == 1);

		GtkContainer* container = GTK_CONTAINER(mWidget);
		ChildIter<UIScrollableContainer::Setup::Packing> iter(setup);
		while(iter.Next())
		{
			gtk_container_add(container, iter.mWidget);
		}
	}
};
