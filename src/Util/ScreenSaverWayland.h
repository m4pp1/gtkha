#pragma once
#include "common.h"

typedef struct _GtkWindow GtkWindow;

namespace Wayland
{
    void Init(GtkWindow* window);
    void Done();

    bool IsScreenSaverActive();
    void ActivateScreenSaver();
}
