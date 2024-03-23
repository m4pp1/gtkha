#pragma once
#include "UI/UIControl.h"

// avoid including gtk.h
typedef struct _GtkWidget      GtkWidget;
typedef struct _GtkCssProvider GtkCssProvider;

struct GtkUIFactoryState : UIFactoryState
{
    GtkWidget* mAttachParent;
    GtkCssProvider* mProvider;
};

UIFactory* CreateGtkUIFactory();
