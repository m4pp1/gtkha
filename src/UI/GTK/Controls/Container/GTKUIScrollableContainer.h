#pragma once
#include "UI/GTK/Controls/Container/GTKUIContainer.h"

class GtkUIScrollableContainer : public GtkUIContainer
{
public:
	GtkUIScrollableContainer(const GtkUIFactoryState& globals, const UIScrollableContainer& uiState)
		: GtkUIContainer(globals, uiState)
	{
		GtkWidget* widget = gtk_scrolled_window_new(nullptr, nullptr);

		// TODO: don't just force vertical scrolling
		gtk_scrolled_window_set_policy(
			GTK_SCROLLED_WINDOW(widget),
			GTK_POLICY_NEVER,
			GTK_POLICY_AUTOMATIC);

		mWidget = widget;
	}

	void ContainerApply(const UIControl& uiControl, const UIScrollableContainer::Setup& setup)
	{
		const UIScrollableContainer& uiState = (const UIScrollableContainer&)uiControl;
		//GtkFrame* parentWidget = GTK_FRAME(mWidget);

		// https://docs.gtk.org/gtk3/class.ScrolledWindow.html
		// - "GtkScrolledWindow is a container that accepts a single child..."
		// - fail early, instead of with the confusing: 
		//   gtk_scrolled_window_add: assertion 'child_widget == NULL' failed
		assert(setup.mChildren.size() == 1);

		GtkContainer* container = GTK_CONTAINER(mWidget);
		ChildIter<UIScrollableContainer::Setup::Packing> iter(setup);
		while(iter.Next())
		{
			gtk_container_add(container, iter.mWidget);
		}
	}
};
