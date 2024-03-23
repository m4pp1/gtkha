#pragma once
#include "UI/UIFactory.h"

// avoid including gtk.h
typedef struct _GtkWidget      GtkWidget;
typedef struct _GtkCssProvider GtkCssProvider;

struct GtkUIFactoryState : UIFactory::State
{
    GtkWidget* mAttachParent;
    GtkCssProvider* mProvider;
};

UIFactory* CreateGtkUIFactory();
