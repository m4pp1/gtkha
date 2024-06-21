// Hopefully can refactor this into something in ScreenSaver.h and have that use more DPMS methods rather than shelling out to xset
// copy DISPLAY and WAYLAND_DISPLAY settings into environment in .vscode/launch.json

#include "Util/Wayland.h"
#include <gdk/gdk.h>
#include <gdk/gdkwayland.h>
#include <gdk/gdkx.h>
#include <gtk/gtk.h>
#include "Util/Exec.h"

// spec
// - https://wayland.app/protocols/idle-inhibit-unstable-v1
// implementation reference:
// - https://github.com/Alexays/Waybar/blob/master/src/modules/idle_inhibitor.cpp
// - https://github.com/Alexays/Waybar/blob/master/src/client.cpp#L26
// - https://github.com/Alexays/Waybar/blob/master/include/client.hpp
// stolen header
// - https://raw.githubusercontent.com/go-gl/glfw/master/v3.2/glfw/glfw/src/wayland-idle-inhibit-unstable-v1-client-protocol.h
// - it looks like it can be generated with "wayland-scanner++" from apt, providing you have the appopriate xml
//   which is presumably what wlr-dpms does
#include "wayland-idle-inhibit-unstable-v1-client-protocol.h"

namespace Wayland
{
    wl_surface* surface;

    wl_display* wl_display;
    wl_registry* registry;

    struct State
    {
        zwp_idle_inhibit_manager_v1* idle_inhibit_manager = nullptr;
    } gState;

    zwp_idle_inhibitor_v1* idle_inhibitor = nullptr;

    void handleGlobal(void* data, wl_registry* registry, uint32_t name, const char* interface, uint32_t version)
    {
        State* state = static_cast<State*>(data);
        //printf("handleGlobal() got interface %s\n", interface);

        #if 0
        if (strcmp(interface, zxdg_output_manager_v1_interface.name) == 0 &&
            version >= ZXDG_OUTPUT_V1_NAME_SINCE_VERSION)
        {
            state->xdg_output_manager = static_cast<struct zxdg_output_manager_v1 *>(wl_registry_bind(
                registry, name, &zxdg_output_manager_v1_interface, ZXDG_OUTPUT_V1_NAME_SINCE_VERSION));
        }
        else 
        #endif
        if (strcmp(interface, zwp_idle_inhibit_manager_v1_interface.name) == 0)
        {
            state->idle_inhibit_manager = static_cast<zwp_idle_inhibit_manager_v1 *>(
                wl_registry_bind(registry, name, &zwp_idle_inhibit_manager_v1_interface, 1));
        }
    }

    void handleGlobalRemove(void *data, wl_registry* registry, uint32_t name)
    {
        // Nothing here
    }

    const wl_registry_listener registry_listener =
    {
        .global = handleGlobal,
        .global_remove = handleGlobalRemove,
    };

    // waybar::modules::IdleInhibitor::update()
    void SetInhibitorEnabled(bool enabled)
    {
        if (enabled)
        {
            assert(gState.idle_inhibit_manager);

            if (idle_inhibitor == nullptr)
            {
                idle_inhibitor = zwp_idle_inhibit_manager_v1_create_inhibitor(gState.idle_inhibit_manager, surface);
            }
        }
        else
        {
            if (idle_inhibitor)
            {
                zwp_idle_inhibitor_v1_destroy(idle_inhibitor);
                idle_inhibitor = nullptr;
            }
        }        
    }

    bool IsInhibitorEnabled()
    {
        return (idle_inhibitor != nullptr);
    }

    int Bang_DisableScreenSaver()
    {
        SetInhibitorEnabled(true);
        return 0;
    }

    int Bang_EnableScreenSaver()
    {
        SetInhibitorEnabled(false);
        return 0;
    }

    int Bang_IsScreenSaverEnabled()
    {
        bool screenSaverEnabled = !IsInhibitorEnabled();
        int ret = screenSaverEnabled ? 0 : 1;
        //printf("Bang_IsScreenSaverEnabled() returned %d (manager=%p, inhibitor=%p)\n", ret, gState.idle_inhibit_manager, idle_inhibitor);

        return ret;
    }
}

void Wayland::Init(GtkWindow* window)
{
    // waybar::Client::main()
    GdkDisplay* gdk_display = gdk_display_get_default();
    bool is_wayland = GDK_IS_WAYLAND_DISPLAY(gdk_display);
    bool is_x11 = GDK_IS_X11_DISPLAY(gdk_display);

    printf("is_wayland=%d is_x11=%d\n", is_wayland, is_x11);

    if (is_wayland)
    {
        if (wl_display = gdk_wayland_display_get_wl_display(gdk_display))
        {
            // FROM waybar::Client::bindInterfaces()
            // registry_listener contains callbacks, so should call handleGlobal()
            registry = wl_display_get_registry(wl_display);

            wl_registry_add_listener(registry, &registry_listener, &gState);
            wl_display_roundtrip(wl_display);

            // waybar::Bar::onMap()
            GdkWindow* gdk_window = gtk_widget_get_window(GTK_WIDGET(window));
            assert(gdk_window);

            surface = gdk_wayland_window_get_wl_surface(gdk_window);
            assert(surface);

            printf("idle_inhibit_manager=%p\n", gState.idle_inhibit_manager);

            Exec::RegisterBang("ss_is_enabled", Bang_IsScreenSaverEnabled);
            Exec::RegisterBang("ss_enable", Bang_EnableScreenSaver);
            Exec::RegisterBang("ss_disable", Bang_DisableScreenSaver);
        }
    }
}

void Wayland::Done()
{
    // kill inhibitor if we created one
    SetInhibitorEnabled(false);
}

void Wayland::SetScreenSaverEnabled(bool screenSaverEnable)
{
    // tbh this is a bit of a flaky assumption, but if we didn't enable the inhibitor, it's likely the screen saver is enabled
    bool inhibitorEnable = !screenSaverEnable;

    SetInhibitorEnabled(inhibitorEnable);
}

bool Wayland::IsScreenSaverEnabled()
{
    return IsInhibitorEnabled() == false;
}
