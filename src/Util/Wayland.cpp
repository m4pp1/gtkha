// Hopefully can refactor this into something in ScreenSaver.h and have that use more DPMS methods rather than shelling out to xset
// copy DISPLAY and WAYLAND_DISPLAY settings into environment in .vscode/launch.json

#include "Util/Wayland.h"
#include <gdk/gdk.h>
#include <gdk/gdkwayland.h>
#include <gdk/gdkx.h>
#include <gtk/gtk.h>
#include "Util/Exec.h"

//#define USE_OUTPUT_POWER_MANAGEMENT // unusable: pi5 bookworm just returns .failed (see wlr-output-power-management-unstable-v1.xml failed event reasons)
//#define USE_KDE_IDLE // allows us to add custom timeouts (per swayidle) with event callbacks. since we cant trigger dpms, this doesn't seem much use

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
#include "Wayland/idle-inhibit-unstable-v1.h"

#ifdef USE_OUTPUT_POWER_MANAGEMENT
#include "Wayland/wlr-output-power-management-unstable-v1.h"
#endif

#ifdef USE_KDE_IDLE
// examples
// - https://github.com/swaywm/wlroots/blob/master/examples/idle.c
// - https://codeberg.org/dnkl/fnott/src/branch/master/wayland.c
// this has been replaced by ext_idle_notification_v1, but pi doesn't support that yet
// we can see this similar functionality in 
// - https://github.com/lilydjwg/dpms-off (rust)
// - older versions support the older protocol
// - the timeout 'before' comes in on the commandline in ms
#include "Wayland/org_kde_kwin_idle_timeout.h"
#endif

namespace Wayland
{
    wl_surface* surface;

    struct wl_display* wl_display;
    struct wl_registry* registry;

    struct State
    {
        zwp_idle_inhibit_manager_v1* idle_inhibit_manager = nullptr;
    } gState;

    zwp_idle_inhibitor_v1* idle_inhibitor = nullptr;

    #ifdef USE_OUTPUT_POWER_MANAGEMENT
    //
    // output_power
    // https://code.hyprland.org/hyprwm/wlroots-hyprland/src/commit/46a686ce6b02724f42b8d9ab8b7aeed958d4c7f6/examples/output-power-management.c
    //

    struct Output
    {
        struct wl_output* wl_output;
        zwlr_output_power_v1* output_power;
        wl_list link;
    };

    static wl_list outputs;
    static zwlr_output_power_manager_v1* output_power_manager = NULL;

    void output_power_handle_mode(void* data, struct zwlr_output_power_v1* output_power, /*enum zwlr_output_power_v1_mode*/uint32_t mode)
    {
        struct Output* output = static_cast<Output*>(data);

        switch (mode)
        {
        case ZWLR_OUTPUT_POWER_V1_MODE_OFF:
            printf("Output %p disabled\n", output);
            break;
        case ZWLR_OUTPUT_POWER_V1_MODE_ON:
            printf("Output %p enabled\n", output);
            break;
        }

    }

    void output_power_handle_failed(void* data, struct zwlr_output_power_v1* output_power)
    {
	    fprintf(stderr, "failed to set output power mode\n");
	    //exit(EXIT_FAILURE);
    }

    static const struct zwlr_output_power_v1_listener output_power_listener = {
        .mode = output_power_handle_mode,
        .failed = output_power_handle_failed,
    };
    #endif

    #ifdef USE_KDE_IDLE
    org_kde_kwin_idle* idle = nullptr;
    wl_seat* seat = nullptr;

    org_kde_kwin_idle_timeout* timer = nullptr;

    static void on_idle(void* data, struct org_kde_kwin_idle_timeout* org_kde_kwin_idle_timeout)
    {
        printf("idle\n");
    }

    static void on_resumed(void *data, struct org_kde_kwin_idle_timeout *org_kde_kwin_idle_timeout)
    {
        printf("resumed\n");
    }

    static org_kde_kwin_idle_timeout_listener idle_listener = 
    {
        .idle = on_idle,
        .resumed = on_resumed,
    };
    #endif

    // wl_registry

    void handleGlobal(void* data, wl_registry* registry, uint32_t name, const char* interface, uint32_t version)
    {
        //printf("handleGlobal() got interface %s\n", interface);

        if (strcmp(interface, zwp_idle_inhibit_manager_v1_interface.name) == 0)
        {
            State* state = static_cast<State*>(data);
            state->idle_inhibit_manager = static_cast<zwp_idle_inhibit_manager_v1 *>(
                wl_registry_bind(registry, name, &zwp_idle_inhibit_manager_v1_interface, 1));
        }
        #ifdef USE_OUTPUT_POWER_MANAGEMENT
        else if (strcmp(interface, wl_output_interface.name) == 0)
        {
            Output* output = static_cast<Output*>(calloc(1, sizeof(Output)));
            output->wl_output = static_cast<wl_output*>(
                wl_registry_bind(registry, name, &wl_output_interface, 1));

            wl_list_insert(&outputs, &output->link);
        }
        else if (strcmp(interface, zwlr_output_power_manager_v1_interface.name) == 0)
        {
            output_power_manager = static_cast<zwlr_output_power_manager_v1*>(
                wl_registry_bind(registry, name, &zwlr_output_power_manager_v1_interface, 1));
    	}
        #endif
        #ifdef USE_KDE_IDLE
        if (strcmp(interface, org_kde_kwin_idle_interface.name) == 0)
        {
            idle = static_cast<org_kde_kwin_idle*>(
                wl_registry_bind(registry, name, &org_kde_kwin_idle_interface, 1));
        }
        else if (strcmp(interface, "wl_seat") == 0)
        {
            seat = static_cast<wl_seat*>(
                wl_registry_bind(registry, name, &wl_seat_interface, 1));
        }        
        #endif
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
            #ifdef USE_OUTPUT_POWER_MANAGEMENT
            // output-power-management
            wl_list_init(&outputs);
            #endif

            // waybar::Client::bindInterfaces()
            // registry_listener contains callbacks, so should call handleGlobal()
            registry = wl_display_get_registry(wl_display);

            wl_registry_add_listener(registry, &registry_listener, &gState);
            wl_display_roundtrip(wl_display);

            // waybar::Bar::onMap()
            GdkWindow* gdk_window = gtk_widget_get_window(GTK_WIDGET(window));
            assert(gdk_window);

            surface = gdk_wayland_window_get_wl_surface(gdk_window);
            assert(surface);

            // idle
            printf("idle_inhibit_manager=%p\n", gState.idle_inhibit_manager);

            Exec::RegisterBang("ss_is_enabled", Bang_IsScreenSaverEnabled);
            Exec::RegisterBang("ss_enable", Bang_EnableScreenSaver);
            Exec::RegisterBang("ss_disable", Bang_DisableScreenSaver);

            // power
            #ifdef USE_OUTPUT_POWER_MANAGEMENT
            Output *output;
            wl_list_for_each(output, &outputs, link)
            {
		        output->output_power = zwlr_output_power_manager_v1_get_output_power(output_power_manager, output->wl_output);
		        zwlr_output_power_v1_add_listener(output->output_power, &output_power_listener, output);
            }
            wl_display_roundtrip(wl_display);
            #endif

            // timeout
            #ifdef USE_KDE_IDLE
            printf("idle:%p seat=%p\n", idle, seat);
            if (idle && seat)
            {
                uint32_t timer_secs = 1;
                timer = org_kde_kwin_idle_get_idle_timeout(idle, seat, timer_secs * 1000);
                if (timer)
                    org_kde_kwin_idle_timeout_add_listener(timer, &idle_listener, &timer);
            }
            #endif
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
