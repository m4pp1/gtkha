#include <string>

class Curl
{
public:
  Curl();
  ~Curl();

  std::string Get(const char* path);
  std::string PutJson(const char* path, const char* json, const bool put = true);

private:
  static size_t CurlWrite_CallbackFunc_StdString(void *contents, size_t size, size_t nmemb, std::string *s);
};
