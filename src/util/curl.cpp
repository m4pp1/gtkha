// curl
// - https://stackoverflow.com/questions/7569826/send-string-in-put-request-with-libcurl

#include "util/curl.h"
#include <curl/curl.h>
#include <assert.h>
#include <string.h>

//#define NOISY_CURL

//
//
//

Curl::Headers::~Headers()
{
  curl_slist_free_all(slist);
}

void Curl::Headers::Add(const char* string)
{
  assert(string);
  slist = curl_slist_append(slist, string);
}

//
//
//

Curl::Curl()
{
  curl_global_init(CURL_GLOBAL_ALL);
}

Curl::~Curl()
{
  curl_global_cleanup();
}

std::string Curl::Get(const char* url, const Curl::Headers* headers, const bool ssl)
{
  CURL* curl = curl_easy_init();
  assert(curl);

  curl_easy_setopt(curl, CURLOPT_URL, url);

  if (headers)
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers->slist);    

  if (ssl)
    curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL); // apparently not necessary
  else
  {
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, false);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, false);
  }

  std::string result;
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, CurlWrite_CallbackFunc_StdString);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &result);

  #ifdef NOISY_CURL
  printf("GET url:%s\n", url);
  #endif

  CURLcode res = curl_easy_perform(curl);
  if (res != CURLE_OK)
    printf("failed with %d\n", res);
  #ifdef NOISY_CURL
  else
    printf("returned: %s\n", result.c_str());
  #endif

  curl_easy_cleanup(curl);

  return result;
}

std::string Curl::Put(const char* url, const Headers* headers, const char* data, const bool put)
{
  CURL* curl = curl_easy_init();
  assert(curl);

  curl_easy_setopt(curl, CURLOPT_URL, url);

  if (headers)
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers->slist);    

  if (put)
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PUT");

  curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, strlen(data));

  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, false);  /*Not Recommended to use but since certificates are not available this is a workaround added*/
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, false);  /*Not Recommended to use but since certificates are not available this is a workaround added*/

  #ifdef NOISY_CURL
  printf("PUT url:%s data:%s\n", url, data);
  #endif

  std::string result;
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, CurlWrite_CallbackFunc_StdString);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &result);

  //curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

  CURLcode res = curl_easy_perform(curl);
  if (res != CURLE_OK)
    printf("reqeust to %s failed with %d\n", url, res);
  #ifdef NOISY_CURL
  else
    printf("returned: %s\n", result.c_str());
  #endif

  curl_easy_cleanup(curl);

  return result;
}

// https://stackoverflow.com/questions/2329571/c-libcurl-get-output-into-a-string
 size_t Curl::CurlWrite_CallbackFunc_StdString(void *contents, size_t size, size_t nmemb, std::string *s)
{
    size_t newLength = size*nmemb;
    try
    {
        s->append((char*)contents, newLength);
    }
    catch(std::bad_alloc &e)
    {
        //handle memory problem
        return 0;
    }
    return newLength;
}

#if 0
void CurlDemo()
{
  curl_global_init(CURL_GLOBAL_ALL);
  CURL* curl = curl_easy_init();
  assert(curl);
  //curl_easy_setopt(curl, CURLOPT_URL, "http://odroid/lights.php");
  //curl_easy_setopt(curl, CURLOPT_POSTFIELDS, "index=2&state=on");

  char json[] = "{\"on\": true}";

  curl_easy_setopt(curl, CURLOPT_URL, "https://192.168.86.28/api/rP5mE9iD3Xf7AIXbm1pmhzHdgQ6SVkutABIiKjUq/groups/2/action");

  struct curl_slist* slist = NULL;
  slist = curl_slist_append(slist, "Content-Type: application/json");
  curl_easy_setopt(curl, CURLOPT_HTTPHEADER, slist);

  curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PUT");
  #if 1
  printf("%s\n", json);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDS, &json);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, strlen(json));
  #else
  curl_easy_setopt(curl, CURLOPT_POSTFIELDS, "{\"on\":'true'}");
  #endif

  //curl_easy_setopt(curl, CURLOPT_RETURNTRANSFER, true);
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, FALSE);  /*Not Recommended to use but since certificates are not available this is a workaround added*/
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, FALSE);  /*Not Recommended to use but since certificates are not available this is a workaround added*/

  CURLcode res = curl_easy_perform(curl);
  if (res != CURLE_OK)
      printf("failed with %d\n", res);

  curl_slist_free_all(slist);

  curl_easy_cleanup(curl);
  curl_global_cleanup();
}
#endif
