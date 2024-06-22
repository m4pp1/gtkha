#pragma once
#include "common.h"

typedef struct _GtkWindow GtkWindow;

namespace Wayland
{
    void Init(GtkWindow* window);
    void Done();

    enum class API
    {
        X11,
        Wayland,

        Num
    };
    API GetAPI();

    /*void SetScreenSaverEnabled(bool screenSaverEnable);
    bool IsScreenSaverEnabled();*/

    bool IsScreenSaverActive();
    void ActivateScreenSaver();
}
