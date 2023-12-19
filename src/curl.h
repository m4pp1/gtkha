#pragma once
#include "common.h"

class Curl
{
public:
  struct Headers
  {
    ~Headers();

    void Add(const char* string);

    struct curl_slist* slist = NULL;
  };

  Curl();
  ~Curl();

  std::string Get(const char* url, const Headers* headers, const bool ssl = false);
  std::string Put(const char* url, const Headers* headers, const char* data, const bool put = true);

private:
  static size_t CurlWrite_CallbackFunc_StdString(void *contents, size_t size, size_t nmemb, std::string *s);
};
