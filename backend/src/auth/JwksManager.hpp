#pragma once

#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <string>

#include "config/Config.hpp"

namespace license_server {

struct JwkKey {
    std::string kid;
    std::string kty;
    std::string alg;
    std::string n;
    std::string e;
    std::string x;
    std::string y;
    std::string crv;
};

class JwksManager {
public:
    explicit JwksManager(const JwtConfig& cfg);

    std::optional<JwkKey> get_key(const std::string& kid);
    std::vector<JwkKey>   get_all_keys();
    void                  refresh();

private:
    JwtConfig   cfg_;
    std::map<std::string, JwkKey> keys_;
    std::chrono::steady_clock::time_point last_refresh_;
    std::mutex  mu_;

    void fetch_and_parse(const std::string& url);
    bool needs_refresh() const;
};

}
