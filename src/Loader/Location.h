#pragma once
#include "Device/Live/Page.h" // Page, EPageLocation
#include "UI/GTK/GTKUIFactory.h"
#include <gtk/gtk.h>

struct Sidebar;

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

class StackPageLocationHandler : public PageLocationHandler
{
public:
	StackPageLocationHandler(GtkCssProvider* provider, GtkWidget* stack, Sidebar& sidebar);

protected:
	virtual void HandlePage(const Page* page) override;

private:
	GtkWidget* mStack;
	Sidebar& mSidebar;
};

//
//
//

class GutterPageLocationHander : public PageLocationHandler
{
public:
	GutterPageLocationHander(GtkCssProvider* provider, GtkWidget* parent);

protected:
	virtual void HandlePage(const Page* page) override;

private:
	GtkWidget* mParent;
};
