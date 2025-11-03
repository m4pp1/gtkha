#pragma once
#include <include/cef_browser.h>

void server_init();
void server_set_browser(CefRefPtr<CefBrowser> browser);
int server_callback(void* param);
