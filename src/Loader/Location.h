#pragma once
#include "Device/Live/Page.h" // Page, EPageLocation
#include "UI/GTK/GTKUIFactory.h"
#include <gtk/gtk.h>

struct Sidebar;

// internal
class PageLocationHandler
{
public:
	PageLocationHandler(EPageLocation pageLocation, GtkCssProvider* provider);

	void HandlePages();

protected:
	void Internal_Create(GtkWidget* parent, const Page* page);

	virtual void HandlePage(const Page* page) = 0;

private:
	EPageLocation mPageLocation;
	GtkCssProvider* mProvider;
};

//
//
//

void HandleStackPages(GtkCssProvider* provider, GtkWidget* stack, Sidebar& sidebar);
void HandleGutterPages(GtkCssProvider* provider, GtkWidget* parent);
