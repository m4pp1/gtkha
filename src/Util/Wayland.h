#pragma once
#include "common.h"

typedef struct _GtkWindow GtkWindow;

namespace Wayland
{
    void Init(GtkWindow* window);
    void Done();

    void SetScreenSaverEnabled(bool screenSaverEnable);
    bool IsScreenSaverEnabled();
}
