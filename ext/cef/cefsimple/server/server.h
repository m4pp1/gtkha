#pragma once
#include <include/cef_command_line.h>
#include <include/cef_browser.h>
#include <include/views/cef_window.h>
#include "../simple_handler.h"

void server_init();
void server_modify_command_line(CefRefPtr<CefCommandLine> command_line);
void server_set_handler(CefRefPtr<SimpleHandler> handler);
void server_set_window(CefRefPtr<CefWindow> window);
const char16_t* server_get_title();
void server_set_browser(CefRefPtr<CefBrowser> browser);
void server_initgtk();
void server_listen();
