#pragma once
#include "common.h"
#include <gtk/gtk.h>

class MPD;

class Chooser
{
public:
    Chooser(MPD& MPD);

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, bool usePages);

private:
    MPD& mMPD;
};
