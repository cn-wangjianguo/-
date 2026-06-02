#ifndef SMARTHOME_HTTP_CLIENT_H
#define SMARTHOME_HTTP_CLIENT_H

#include <map>
#include <string>

struct HttpResponse {
    long status = 0;
    std::string body;
    std::string error;
};

class HttpClient {
public:
    HttpResponse get(const std::string &url, long timeoutSeconds = 5) const;
};

std::string buildSignedQuery(const std::map<std::string, std::string> &params, const std::string &secret);

#endif
