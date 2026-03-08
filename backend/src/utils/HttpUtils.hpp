#pragma once

#include <functional>
#include <optional>
#include <string>

namespace license_server {

struct HttpResponse {
    int         status_code{0};
    std::string body;
    bool        ok() const { return status_code >= 200 && status_code < 300; }
};

HttpResponse http_get(const std::string& url,
                      const std::vector<std::string>& headers = {});

HttpResponse http_post_form(const std::string& url,
                            const std::vector<std::pair<std::string,std::string>>& fields,
                            const std::vector<std::string>& headers = {});

HttpResponse http_post_json(const std::string& url,
                            const std::string& json_body,
                            const std::vector<std::string>& headers = {});

std::string url_encode(const std::string& s);

}
