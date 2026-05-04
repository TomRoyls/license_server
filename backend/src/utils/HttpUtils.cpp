#include "HttpUtils.hpp"

#include <curl/curl.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace license_server {

namespace {

size_t write_cb(void* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* buf = static_cast<std::string*>(userdata);
    buf->append(static_cast<char*>(ptr), size * nmemb);
    return size * nmemb;
}

struct CurlHandle {
    CURL* h;
    CurlHandle() : h(curl_easy_init()) {
        if (!h) throw std::runtime_error("curl_easy_init failed");
    }
    ~CurlHandle() { curl_easy_cleanup(h); }
    operator CURL*() const { return h; }
};

struct CurlSList {
    curl_slist* list{nullptr};
    ~CurlSList() { if (list) curl_slist_free_all(list); }
    void append(const std::string& h) { list = curl_slist_append(list, h.c_str()); }
};

HttpResponse do_request(CurlHandle& h, const std::vector<std::string>& extra_headers) {
    std::string body;
    curl_easy_setopt(h, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(h, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(h, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(h, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(h, CURLOPT_MAXREDIRS, 5L);

    CurlSList headers;
    for (const auto& hdr : extra_headers) headers.append(hdr);
    if (headers.list) curl_easy_setopt(h, CURLOPT_HTTPHEADER, headers.list);

    CURLcode res = curl_easy_perform(h);
    if (res != CURLE_OK) {
        throw std::runtime_error(std::string("curl error: ") + curl_easy_strerror(res));
    }

    long code = 0;
    curl_easy_getinfo(h, CURLINFO_RESPONSE_CODE, &code);
    return {static_cast<int>(code), std::move(body)};
}

}

HttpResponse http_get(const std::string& url, const std::vector<std::string>& headers) {
    CurlHandle h;
    curl_easy_setopt(h, CURLOPT_URL, url.c_str());
    curl_easy_setopt(h, CURLOPT_HTTPGET, 1L);
    return do_request(h, headers);
}

HttpResponse http_post_form(const std::string& url,
                            const std::vector<std::pair<std::string,std::string>>& fields,
                            const std::vector<std::string>& headers) {
    CurlHandle h;
    curl_easy_setopt(h, CURLOPT_URL, url.c_str());

    std::ostringstream body;
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i) body << '&';
        char* k = curl_easy_escape(h, fields[i].first.c_str(), 0);
        char* v = curl_easy_escape(h, fields[i].second.c_str(), 0);
        body << k << '=' << v;
        curl_free(k);
        curl_free(v);
    }
    std::string body_str = body.str();

    curl_easy_setopt(h, CURLOPT_POSTFIELDS, body_str.c_str());

    std::vector<std::string> merged = headers;
    merged.push_back("Content-Type: application/x-www-form-urlencoded");
    return do_request(h, merged);
}

HttpResponse http_post_json(const std::string& url,
                            const std::string& json_body,
                            const std::vector<std::string>& headers) {
    CurlHandle h;
    curl_easy_setopt(h, CURLOPT_URL, url.c_str());
    curl_easy_setopt(h, CURLOPT_POSTFIELDS, json_body.c_str());

    std::vector<std::string> merged = headers;
    merged.push_back("Content-Type: application/json");
    return do_request(h, merged);
}

std::string url_encode(const std::string& s) {
    CurlHandle h;
    char* encoded = curl_easy_escape(h, s.c_str(), static_cast<int>(s.size()));
    std::string result(encoded);
    curl_free(encoded);
    return result;
}

}
