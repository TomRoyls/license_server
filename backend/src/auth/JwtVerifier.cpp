#ifndef JWT_DISABLE_PICOJSON
#define JWT_DISABLE_PICOJSON
#endif
#include "JwtVerifier.hpp"

#include <fstream>
#include <stdexcept>
#include <jwt-cpp/traits/nlohmann-json/defaults.h>

namespace license_server {

JwtVerifier::JwtVerifier(const JwtConfig& cfg,
                         std::string groups_claim,
                         std::shared_ptr<JwksManager> jwks)
    : cfg_(cfg), groups_claim_(std::move(groups_claim)), jwks_(std::move(jwks)) {}

JwtClaims JwtVerifier::extract_claims(const std::string& token) const {
    auto decoded = jwt::decode(token);
    JwtClaims c;
    auto payload = decoded.get_payload_json();
    c.raw   = payload;
    c.sub   = payload.contains("sub")   ? payload.at("sub").get<std::string>()   : "";
    c.iss   = payload.contains("iss")   ? payload.at("iss").get<std::string>()   : "";
    c.email = payload.contains("email") ? payload.at("email").get<std::string>() : "";
    c.name  = payload.contains("name")  ? payload.at("name").get<std::string>()  : "";
    if (payload.contains("exp") && payload["exp"].is_number())
        c.exp = payload["exp"].get<int64_t>();
    if (payload.contains("iat") && payload["iat"].is_number())
        c.iat = payload["iat"].get<int64_t>();
    if (payload.contains(groups_claim_) && payload[groups_claim_].is_array())
        c.groups = payload[groups_claim_].get<std::vector<std::string>>();
    return c;
}

std::optional<JwtClaims> JwtVerifier::verify_with_jwks(const std::string& token) const {
    try {
        auto decoded = jwt::decode(token);

        // Verify the algorithm in the JWT header matches what we expect
        std::string alg;
        try { alg = decoded.get_algorithm(); } catch (...) {}

        std::string kid;
        try { kid = decoded.get_key_id(); } catch (...) {}

        auto keys = jwks_->get_all_keys();
        for (const auto& k : keys) {
            if (!kid.empty() && k.kid != kid) continue;
            if (k.kty != "RSA" && k.kty != "EC") continue;

            try {
                if (k.kty == "RSA" && !k.n.empty() && !k.e.empty()) {
                    if (!alg.empty() && alg != "RS256") continue;
                    auto pub_key = jwt::helper::create_public_key_from_rsa_components(k.n, k.e);
                    auto verifier = jwt::verify()
                        .allow_algorithm(jwt::algorithm::rs256(pub_key));
                    if (!cfg_.issuer.empty())
                        verifier = std::move(verifier).with_issuer(cfg_.issuer);
                    if (!cfg_.audience.empty())
                        verifier = std::move(verifier).with_audience(cfg_.audience);
                    verifier.verify(decoded);
                    return extract_claims(token);
                } else if (k.kty == "EC" && !k.x.empty() && !k.y.empty()) {
                    if (!alg.empty() && alg != "ES256") continue;
                    auto pub_key = jwt::helper::create_public_key_from_ec_components(k.crv, k.x, k.y);
                    auto verifier = jwt::verify()
                        .allow_algorithm(jwt::algorithm::es256(pub_key));
                    if (!cfg_.issuer.empty())
                        verifier = std::move(verifier).with_issuer(cfg_.issuer);
                    if (!cfg_.audience.empty())
                        verifier = std::move(verifier).with_audience(cfg_.audience);
                    verifier.verify(decoded);
                    return extract_claims(token);
                }
            } catch (...) {
                continue;
            }
        }
    } catch (...) {}
    return std::nullopt;
}

std::optional<JwtClaims> JwtVerifier::verify_with_pem(const std::string& token) const {
    try {
        std::string pem;
        if (!cfg_.pem_file.empty()) {
            std::ifstream f(cfg_.pem_file);
            if (!f) throw std::runtime_error("Cannot open PEM file: " + cfg_.pem_file);
            pem.assign(std::istreambuf_iterator<char>(f), {});
        }
        auto verifier = jwt::verify()
            .allow_algorithm(jwt::algorithm::rs256(pem));
        if (!cfg_.issuer.empty())   verifier = std::move(verifier).with_issuer(cfg_.issuer);
        if (!cfg_.audience.empty()) verifier = std::move(verifier).with_audience(cfg_.audience);
        auto decoded = jwt::decode(token);
        verifier.verify(decoded);
        return extract_claims(token);
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<JwtClaims> JwtVerifier::verify_with_secret(const std::string& token) const {
    try {
        auto verifier = jwt::verify()
            .allow_algorithm(jwt::algorithm::hs256{cfg_.secret});
        if (!cfg_.issuer.empty())   verifier = std::move(verifier).with_issuer(cfg_.issuer);
        if (!cfg_.audience.empty()) verifier = std::move(verifier).with_audience(cfg_.audience);
        auto decoded = jwt::decode(token);
        verifier.verify(decoded);
        return extract_claims(token);
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<JwtClaims> JwtVerifier::verify(const std::string& token) const {
    switch (cfg_.key_source) {
        case JwtKeySource::JWKS:    return verify_with_jwks(token);
        case JwtKeySource::PemFile: return verify_with_pem(token);
        case JwtKeySource::Secret:  return verify_with_secret(token);
    }
    return std::nullopt;
}

}
