#pragma once

void gtk_initialize();

typedef int(*MyGtkCallback)(void* param);
void gtk_init_callback(MyGtkCallback callback, void* param);
