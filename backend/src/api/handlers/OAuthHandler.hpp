#pragma once

#include <string>
#include <unordered_map>
#include <mutex>

#include <crow.h>
#include <nlohmann/json.hpp>

#include "api/middleware/AuthMiddleware.hpp"
#include "auth/JwtVerifier.hpp"
#include "auth/OAuthManager.hpp"
#include "session/SessionManager.hpp"
#include "services/UserService.hpp"
#include "config/Config.hpp"

namespace license_server {

class OAuthHandler {
public:
    OAuthHandler(OAuthManager& oauth,
                 JwtVerifier& verifier,
                 SessionManager& sessions,
                 UserService& users,
                 const OAuthConfig& oauth_cfg)
        : oauth_(oauth), verifier_(verifier), sessions_(sessions),
          users_(users), oauth_cfg_(oauth_cfg) {}

    crow::response handle_login(const crow::request& req);
    crow::response handle_login_json(const crow::request& req);
    crow::response handle_callback(const crow::request& req);
    crow::response handle_logout(const crow::request& req,
                                  const AuthMiddleware::context& ctx);
    crow::response handle_me(const crow::request& req,
                              const AuthMiddleware::context& ctx);

private:
    OAuthManager&   oauth_;
    JwtVerifier&    verifier_;
    SessionManager& sessions_;
    UserService&    users_;
    const OAuthConfig& oauth_cfg_;

    std::unordered_map<std::string, PkceChallenge> pending_states_;
    std::mutex state_mu_;
};

}
