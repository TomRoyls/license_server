#pragma once

#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "JwksManager.hpp"
#include "config/Config.hpp"

namespace license_server {

struct JwtClaims {
    std::string              sub;
    std::string              iss;
    std::string              email;
    std::string              name;
    int64_t                  exp{0};
    int64_t                  iat{0};
    std::vector<std::string> groups;
    nlohmann::json           raw;
};

class JwtVerifier {
public:
    // groups_claim comes from OAuthConfig (shared between web UI OIDC and API JWT verification)
    JwtVerifier(const JwtConfig& cfg,
                std::string groups_claim,
                std::shared_ptr<JwksManager> jwks);

    std::optional<JwtClaims> verify(const std::string& token) const;

private:
    JwtConfig                    cfg_;
    std::string                  groups_claim_;
    std::shared_ptr<JwksManager> jwks_;

    std::optional<JwtClaims> verify_with_jwks(const std::string& token) const;
    std::optional<JwtClaims> verify_with_pem(const std::string& token) const;
    std::optional<JwtClaims> verify_with_secret(const std::string& token) const;
    JwtClaims extract_claims(const std::string& token) const;
};

}
