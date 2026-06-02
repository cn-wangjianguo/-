#include "HttpClient.h"
#include "Utils.h"

#include <curl/curl.h>
#include <sstream>

static size_t writeBody(char *ptr, size_t size, size_t nmemb, void *userdata) {
    std::string *body = static_cast<std::string *>(userdata);
    body->append(ptr, size * nmemb);
    return size * nmemb;
}

HttpResponse HttpClient::get(const std::string &url, long timeoutSeconds) const {
    HttpResponse response;
    CURL *curl = curl_easy_init();
    if (!curl) {
        response.error = "curl_easy_init failed";
        return response;
    }
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeBody);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response.body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeoutSeconds);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    CURLcode code = curl_easy_perform(curl);
    if (code != CURLE_OK) {
        response.error = curl_easy_strerror(code);
    }
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.status);
    curl_easy_cleanup(curl);
    return response;
}

std::string buildSignedQuery(const std::map<std::string, std::string> &params, const std::string &secret) {
    std::map<std::string, std::string> sorted = params;
    sorted["secret"] = secret;

    std::ostringstream raw;
    for (auto it = sorted.begin(); it != sorted.end(); ++it) {
        if (it != sorted.begin()) {
            raw << "&";
        }
        raw << it->first << "=" << it->second;
    }
    std::string token = md5Hex(raw.str());

    std::map<std::string, std::string> visible = params;
    visible["token"] = token;
    std::ostringstream query;
    for (auto it = visible.begin(); it != visible.end(); ++it) {
        if (it != visible.begin()) {
            query << "&";
        }
        query << it->first << "=" << it->second;
    }
    return query.str();
}
