#pragma once

#include <string>

namespace musicdl {

struct HttpResponse {
    bool ok = false;
    int status_code = 0;
    std::string body;
    std::string error;
};

class NetworkClient {
public:
    static HttpResponse HttpGet(const std::string& url, int timeout_ms = 8000);
};

} /* namespace musicdl */
