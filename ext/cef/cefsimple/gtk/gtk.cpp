#include "gtk.h"

#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

void gtk_initialize()
{
    printf("initialize_gtk %u.%u.%u\n",
        gtk_get_major_version(), gtk_get_minor_version(), gtk_get_micro_version());
    gtk_init(0, NULL);
}


void gtk_init_callback(MyGtkCallback callback, void* param) {
    const guint TimerIntervalS = 1;
    /*guint timerHandle = */g_timeout_add_seconds(TimerIntervalS, callback, param);
}
