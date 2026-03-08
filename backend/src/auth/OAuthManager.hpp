#pragma once

#include <optional>
#include <string>

#include <nlohmann/json.hpp>

#include "config/Config.hpp"

namespace license_server {

struct OAuthTokens {
    std::string access_token;
    std::string id_token;
    std::string refresh_token;
    int64_t     expires_in{0};
    std::string token_type;
};

struct OAuthUserInfo {
    std::string sub;
    std::string email;
    std::string name;
};

struct PkceChallenge {
    std::string code_verifier;
    std::string code_challenge;
    std::string state;
};

class OAuthManager {
public:
    explicit OAuthManager(OAuthConfig& cfg);

    const OAuthConfig& config() const { return cfg_; }

    std::string   authorization_url(const PkceChallenge& pkce) const;
    OAuthTokens   exchange_code(const std::string& code,
                                const std::string& code_verifier) const;
    OAuthTokens   refresh_tokens(const std::string& refresh_token) const;
    OAuthUserInfo userinfo(const std::string& access_token) const;

    static PkceChallenge generate_pkce();

private:
    OAuthConfig& cfg_;

    void discover();
    static std::string base64url_encode_raw(const std::string& input);
    static std::string sha256_base64url(const std::string& input);
};

}
