#include "OAuthManager.hpp"

#include <array>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

#include <openssl/rand.h>
#include <openssl/sha.h>

#include "utils/HttpUtils.hpp"
#include "utils/UuidUtils.hpp"

namespace license_server {

OAuthManager::OAuthManager(OAuthConfig& cfg) : cfg_(cfg) {
    if (cfg_.authorization_endpoint.empty()) {
        for (int attempt = 0; attempt < 10; ++attempt) {
            try {
                discover();
                return;
            } catch (const std::exception& e) {
                if (attempt == 9) throw;
                std::cerr << "[oauth] OIDC discovery attempt " << (attempt + 1)
                          << " failed: " << e.what() << " — retrying in "
                          << (attempt + 1) << "s\n";
                std::this_thread::sleep_for(std::chrono::seconds(attempt + 1));
            }
        }
    }
}

void OAuthManager::discover() {
    auto resp = http_get(cfg_.discovery_url);
    if (!resp.ok())
        throw std::runtime_error("OIDC discovery failed: " + cfg_.discovery_url);

    auto doc = nlohmann::json::parse(resp.body);
    cfg_.authorization_endpoint = doc.value("authorization_endpoint", "");
    cfg_.token_endpoint          = doc.value("token_endpoint", "");
    cfg_.userinfo_endpoint       = doc.value("userinfo_endpoint", "");
    if (cfg_.authorization_endpoint.empty() || cfg_.token_endpoint.empty())
        throw std::runtime_error("OIDC discovery response missing required endpoints");
}

std::string OAuthManager::sha256_base64url(const std::string& input) {
    unsigned char digest[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(input.data()), input.size(), digest);
    return base64url_encode(digest, SHA256_DIGEST_LENGTH);
}

PkceChallenge OAuthManager::generate_pkce() {
    std::array<unsigned char, 32> rand_bytes{};
    RAND_bytes(rand_bytes.data(), static_cast<int>(rand_bytes.size()));
    std::string verifier  = base64url_encode(rand_bytes.data(), rand_bytes.size());
    std::string challenge = sha256_base64url(verifier);
    return PkceChallenge{
        .code_verifier  = std::move(verifier),
        .code_challenge = std::move(challenge),
        .state          = generate_session_id(),
    };
}

std::string OAuthManager::authorization_url(const PkceChallenge& pkce) const {
    return cfg_.authorization_endpoint
        + "?response_type=code"
        + "&client_id="             + url_encode(cfg_.client_id)
        + "&redirect_uri="          + url_encode(cfg_.redirect_uri)
        + "&scope="                 + url_encode(cfg_.scopes)
        + "&state="                 + url_encode(pkce.state)
        + "&code_challenge="        + url_encode(pkce.code_challenge)
        + "&code_challenge_method=S256";
}

OAuthTokens OAuthManager::exchange_code(const std::string& code,
                                         const std::string& code_verifier) const {
    std::vector<std::pair<std::string,std::string>> params = {
        {"grant_type",    "authorization_code"},
        {"code",          code},
        {"redirect_uri",  cfg_.redirect_uri},
        {"client_id",     cfg_.client_id},
        {"client_secret", cfg_.client_secret},
        {"code_verifier", code_verifier},
    };
    auto resp = http_post_form(cfg_.token_endpoint, params);
    if (!resp.ok())
        throw std::runtime_error("Token exchange failed: HTTP " +
                                 std::to_string(resp.status_code));

    auto doc = nlohmann::json::parse(resp.body);
    if (doc.contains("error"))
        throw std::runtime_error("Token exchange error: " +
                                 doc.value("error_description", doc.value("error", "unknown")));

    return OAuthTokens{
        .access_token  = doc.value("access_token",  ""),
        .id_token      = doc.value("id_token",      ""),
        .refresh_token = doc.value("refresh_token", ""),
        .expires_in    = doc.value("expires_in",    static_cast<int64_t>(3600)),
        .token_type    = doc.value("token_type",    "Bearer"),
    };
}

OAuthTokens OAuthManager::refresh_tokens(const std::string& refresh_token) const {
    std::vector<std::pair<std::string,std::string>> params = {
        {"grant_type",    "refresh_token"},
        {"refresh_token", refresh_token},
        {"client_id",     cfg_.client_id},
        {"client_secret", cfg_.client_secret},
    };
    auto resp = http_post_form(cfg_.token_endpoint, params);
    if (!resp.ok())
        throw std::runtime_error("Token refresh failed: HTTP " +
                                 std::to_string(resp.status_code));

    auto doc = nlohmann::json::parse(resp.body);
    return OAuthTokens{
        .access_token  = doc.value("access_token",  ""),
        .id_token      = doc.value("id_token",      ""),
        .refresh_token = doc.value("refresh_token", refresh_token),
        .expires_in    = doc.value("expires_in",    static_cast<int64_t>(3600)),
        .token_type    = doc.value("token_type",    "Bearer"),
    };
}

OAuthUserInfo OAuthManager::userinfo(const std::string& access_token) const {
    if (cfg_.userinfo_endpoint.empty()) return {};
    std::vector<std::string> headers = {"Authorization: Bearer " + access_token};
    auto resp = http_get(cfg_.userinfo_endpoint, headers);
    if (!resp.ok()) return {};
    auto doc = nlohmann::json::parse(resp.body);
    return OAuthUserInfo{
        .sub   = doc.value("sub",   ""),
        .email = doc.value("email", ""),
        .name  = doc.value("name",  ""),
    };
}

}
