#pragma once
#include <include/cef_command_line.h>
#include <include/cef_browser.h>
#include <include/views/cef_window.h>
#include "../simple_handler.h"

void mappy_init();
void mappy_modify_command_line(CefRefPtr<CefCommandLine> command_line);
void mappy_set_handler(CefRefPtr<SimpleHandler> handler);
void mappy_set_window(CefRefPtr<CefWindow> window);
const char16_t* mappy_get_title();
void mappy_set_browser(CefRefPtr<CefBrowser> browser);
void mappy_initgtk();
void mappy_listen();
