#pragma once
#include <include/cef_browser.h>
#include <include/views/cef_window.h>

void server_init();
void server_set_window(CefRefPtr<CefWindow> window);
const char16_t* server_get_title();
void server_set_browser(CefRefPtr<CefBrowser> browser);
int server_callback(void* param);
