#pragma once

#include <optional>
#include <string>
#include <vector>

#include <crow.h>
#include <nlohmann/json.hpp>

#include "auth/JwtVerifier.hpp"
#include "config/Config.hpp"
#include "session/SessionManager.hpp"
#include "services/UserService.hpp"

namespace license_server {

struct AuthContext {
    bool        authenticated{false};
    bool        is_admin{false};
    int64_t     user_id{0};
    std::string external_id;
    std::vector<std::string> groups;
    std::string session_id;
};

inline std::optional<std::string> extract_bearer_token(const crow::request& req) {
    auto auth = req.get_header_value("Authorization");
    if (auth.size() > 7 && auth.substr(0, 7) == "Bearer ")
        return auth.substr(7);
    return std::nullopt;
}

inline std::optional<std::string> extract_session_cookie(const crow::request& req) {
    auto cookie_hdr = req.get_header_value("Cookie");
    std::string name = "ls_session=";
    auto pos = cookie_hdr.find(name);
    if (pos == std::string::npos) return std::nullopt;
    pos += name.size();
    auto end = cookie_hdr.find(';', pos);
    return cookie_hdr.substr(pos, end == std::string::npos ? end : end - pos);
}

class AuthMiddleware {
public:
    struct context {
        AuthContext auth;
    };

    AuthMiddleware(SessionManager& sessions,
                   JwtVerifier& verifier,
                   UserService& users,
                   const OAuthConfig& oauth_cfg)
        : sessions_(sessions), verifier_(verifier), users_(users), oauth_cfg_(oauth_cfg) {}

    void before_handle(crow::request& req, crow::response& res, context& ctx) {
        auto bearer = extract_bearer_token(req);
        if (bearer) {
            auto claims = verifier_.verify(*bearer);
            if (claims) {
                auto user = users_.upsert_from_claims(*claims);
                ctx.auth.authenticated = true;
                ctx.auth.user_id       = user.id;
                ctx.auth.external_id   = user.external_id;
                ctx.auth.groups        = claims->groups;
                ctx.auth.is_admin      = users_.is_global_admin(user, oauth_cfg_.admin_group);
                return;
            }
        }

        auto session_id = extract_session_cookie(req);
        if (session_id) {
            auto session = sessions_.get(*session_id);
            if (session) {
                ctx.auth.authenticated = true;
                ctx.auth.user_id       = session->user_id;
                ctx.auth.is_admin      = session->is_admin;
                ctx.auth.session_id    = session->session_id;

                if (auto user = users_.find_by_id(session->user_id)) {
                    ctx.auth.groups      = user->groups;
                    ctx.auth.external_id = user->external_id;
                    // Recompute admin from current groups — the session
                    // snapshot can be up to 8h stale after a revocation.
                    ctx.auth.is_admin   = users_.is_global_admin(*user, oauth_cfg_.admin_group);
                }
                return;
            }
        }
    }

    void after_handle(crow::request&, crow::response&, context&) {}

private:
    SessionManager& sessions_;
    JwtVerifier&    verifier_;
    UserService&    users_;
    const OAuthConfig& oauth_cfg_;
};

#define REQUIRE_AUTH(ctx) \
    if (!(ctx).auth.authenticated) return unauthorized(); \
    if (!(ctx).auth.is_admin)      return forbidden()

inline crow::response unauthorized(const std::string& msg = "Unauthorized") {
    crow::response res(401);
    res.set_header("Content-Type", "application/json");
    res.body = nlohmann::json{{"error", msg}}.dump();
    return res;
}

inline crow::response forbidden(const std::string& msg = "Forbidden") {
    crow::response res(403);
    res.set_header("Content-Type", "application/json");
    res.body = nlohmann::json{{"error", msg}}.dump();
    return res;
}

inline crow::response not_found(const std::string& msg = "Not found") {
    crow::response res(404);
    res.set_header("Content-Type", "application/json");
    res.body = nlohmann::json{{"error", msg}}.dump();
    return res;
}

inline crow::response bad_request(const std::string& msg) {
    crow::response res(400);
    res.set_header("Content-Type", "application/json");
    res.body = nlohmann::json{{"error", msg}}.dump();
    return res;
}

inline crow::response json_ok(const nlohmann::json& body) {
    crow::response res(200);
    res.set_header("Content-Type", "application/json");
    res.body = body.dump();
    return res;
}

inline crow::response json_created(const nlohmann::json& body) {
    crow::response res(201);
    res.set_header("Content-Type", "application/json");
    res.body = body.dump();
    return res;
}

}
