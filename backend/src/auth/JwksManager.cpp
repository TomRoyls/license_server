#include "JwksManager.hpp"

#include <iostream>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "utils/HttpUtils.hpp"

namespace license_server {

using json = nlohmann::json;

JwksManager::JwksManager(const JwtConfig& cfg) : cfg_(cfg) {
    last_refresh_ = std::chrono::steady_clock::time_point{};
    if (!cfg_.jwks_url.empty()) {
        try {
            fetch_and_parse(cfg_.jwks_url);
        } catch (const std::exception& e) {
            std::cerr << "[auth] JWKS initial fetch failed (will retry on demand): "
                      << e.what() << "\n";
        }
    }
}

bool JwksManager::needs_refresh() const {
    auto elapsed = std::chrono::steady_clock::now() - last_refresh_;
    return elapsed > std::chrono::seconds(cfg_.jwks_refresh_interval_seconds);
}

void JwksManager::fetch_and_parse(const std::string& url) {
    auto resp = http_get(url);
    if (!resp.ok())
        throw std::runtime_error("Failed to fetch JWKS from " + url);

    auto j = json::parse(resp.body);
    std::map<std::string, JwkKey> new_keys;

    for (const auto& k : j.at("keys")) {
        JwkKey key;
        key.kty = k.value("kty", "");
        key.kid = k.value("kid", "");
        key.alg = k.value("alg", "");
        key.n   = k.value("n",   "");
        key.e   = k.value("e",   "");
        key.x   = k.value("x",   "");
        key.y   = k.value("y",   "");
        key.crv = k.value("crv", "");
        if (!key.kid.empty())
            new_keys[key.kid] = std::move(key);
    }

    keys_ = std::move(new_keys);
    last_refresh_ = std::chrono::steady_clock::now();
}

std::optional<JwkKey> JwksManager::get_key(const std::string& kid) {
    std::lock_guard<std::mutex> lock(mu_);
    if (needs_refresh()) refresh();
    auto it = keys_.find(kid);
    if (it == keys_.end()) {
        fetch_and_parse(cfg_.jwks_url);
        it = keys_.find(kid);
    }
    if (it == keys_.end()) return std::nullopt;
    return it->second;
}

std::vector<JwkKey> JwksManager::get_all_keys() {
    std::lock_guard<std::mutex> lock(mu_);
    if (needs_refresh()) refresh();
    std::vector<JwkKey> result;
    result.reserve(keys_.size());
    for (const auto& [k, v] : keys_) result.push_back(v);
    return result;
}

void JwksManager::refresh() {
    if (!cfg_.jwks_url.empty()) {
        try { fetch_and_parse(cfg_.jwks_url); }
        catch (...) {}
    }
}

}
