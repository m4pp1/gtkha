#pragma once
#include <include/cef_browser.h>

void server_init();
const char16_t* server_get_title();
void server_set_browser(CefRefPtr<CefBrowser> browser);
int server_callback(void* param);
