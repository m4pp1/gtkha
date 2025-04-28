#include "Loader/Location.h"
#include "Loader/Layout.h"
#include "Loader/Sidebar.h"

//
//
//

PageLocationHandler::PageLocationHandler(EPageLocation pageLocation, GtkCssProvider* provider)
	: mPageLocation(pageLocation)
	, mProvider(provider)
{
}

void PageLocationHandler::HandlePages()
{
	for(const Page* page : Page::gPages)
		if (page->mLocation == mPageLocation)
			HandlePage(page);
}

void PageLocationHandler::Internal_Create(GtkWidget* parent, const Page* page)
{
	page->mLayout->CreatePage(parent, mProvider);
}

//
// Stack
//

StackPageLocationHandler::StackPageLocationHandler(GtkCssProvider* provider, GtkWidget* stack, Sidebar& sidebar)
	: PageLocationHandler(EPageLocation::Stack, provider)
	, mStack(stack)
	, mSidebar(sidebar)
{
}

void StackPageLocationHandler::HandlePage(const Page* page)
{
	const char* pageName = page->mName.c_str();
	printf("add page %s\n", pageName);

	// create a container
	GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	assert(vbox);

	// add contents
	Internal_Create(vbox, page);

	// add vbox to stack
	gtk_stack_add_titled(GTK_STACK(mStack), vbox, pageName, pageName);

	// register with sidebar
	mSidebar.AddRow(mStack, pageName, page->mIcon);		
}

//
// Gutter
//

GutterPageLocationHander::GutterPageLocationHander(GtkCssProvider* provider, GtkWidget* parent)
	: PageLocationHandler(EPageLocation::Gutter, provider)
	, mParent(parent)
{
}

void GutterPageLocationHander::HandlePage(const Page* page)
{
	Internal_Create(mParent, page);
}
