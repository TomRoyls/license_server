#include "OAuthHandler.hpp"

#include <iostream>
#include <stdexcept>

#include "utils/UuidUtils.hpp"

namespace license_server {

crow::response OAuthHandler::handle_login(const crow::request&) {
    auto pkce = OAuthManager::generate_pkce();
    {
        std::lock_guard lock(state_mu_);
        pending_states_[pkce.state] = pkce;
    }
    auto url = oauth_.authorization_url(pkce);
    crow::response res(302);
    res.set_header("Location", url);
    return res;
}

crow::response OAuthHandler::handle_login_json(const crow::request&) {
    auto pkce = OAuthManager::generate_pkce();
    {
        std::lock_guard lock(state_mu_);
        pending_states_[pkce.state] = pkce;
    }
    auto url = oauth_.authorization_url(pkce);
    return json_ok({{"redirect_url", url}});
}

crow::response OAuthHandler::handle_callback(const crow::request& req) {
    auto params = crow::query_string(req.url_params);
    std::string code  = params.get("code")  ? params.get("code")  : "";
    std::string state = params.get("state") ? params.get("state") : "";
    std::string error = params.get("error") ? params.get("error") : "";

    if (!error.empty())
        return bad_request("OAuth error: " + error);
    if (code.empty() || state.empty())
        return bad_request("Missing code or state");

    PkceChallenge pkce;
    {
        std::lock_guard lock(state_mu_);
        auto it = pending_states_.find(state);
        if (it == pending_states_.end())
            return bad_request("Invalid state");
        pkce = it->second;
        pending_states_.erase(it);
    }

    OAuthTokens tokens;
    try {
        tokens = oauth_.exchange_code(code, pkce.code_verifier);
    } catch (const std::exception& e) {
        return bad_request(std::string("Token exchange failed: ") + e.what());
    }

    std::cerr << "[oauth] access_token empty=" << tokens.access_token.empty()
              << " id_token empty=" << tokens.id_token.empty() << "\n";

    // Prefer access_token for claims extraction — it typically carries
    // custom claims (groups, roles) set by the OIDC provider. The id_token
    // often only contains standard OIDC claims (sub, email, etc.).
    const std::string& token_to_verify = tokens.access_token.empty()
                                         ? tokens.id_token
                                         : tokens.access_token;

    auto claims = verifier_.verify(token_to_verify);
    if (!claims) {
        std::cerr << "[oauth] token verification failed\n";
        return crow::response(401, "{\"error\":\"Invalid token from IdP\"}");
    }

    std::cerr << "[oauth] claims.sub=" << claims->sub
              << " groups.size=" << claims->groups.size() << "\n";
    for (const auto& g : claims->groups)
        std::cerr << "[oauth]   group=" << g << "\n";

    auto user = users_.upsert_from_claims(*claims);
    bool is_admin = users_.is_global_admin(user, oauth_cfg_.admin_group);
    std::cerr << "[oauth] is_admin=" << is_admin
              << " admin_group=" << oauth_cfg_.admin_group << "\n";

    auto session_id = generate_session_id();
    auto expires = std::chrono::system_clock::now() + std::chrono::hours(8);
    SessionData sd{
        .session_id    = session_id,
        .user_id       = user.id,
        .is_admin      = is_admin,
        .access_token  = tokens.access_token,
        .refresh_token = tokens.refresh_token,
        .expires_at    = expires,
    };
    sessions_.create(sd);

    crow::response res(302);
    res.set_header("Location", "/");
    res.set_header("Set-Cookie",
        "ls_session=" + session_id +
        "; HttpOnly; SameSite=Lax; Path=/; Max-Age=28800");
    return res;
}

crow::response OAuthHandler::handle_logout(const crow::request&,
                                             const AuthMiddleware::context& ctx) {
    if (!ctx.auth.session_id.empty())
        sessions_.remove(ctx.auth.session_id);
    crow::response res(302);
    res.set_header("Location", "/login");
    res.set_header("Set-Cookie", "ls_session=; HttpOnly; Path=/; Max-Age=0");
    return res;
}

crow::response OAuthHandler::handle_me(const crow::request&,
                                        const AuthMiddleware::context& ctx) {
    if (!ctx.auth.authenticated)
        return unauthorized();
    return json_ok({
        {"user_id",      ctx.auth.user_id},
        {"external_id",  ctx.auth.external_id},
        {"is_admin",     ctx.auth.is_admin},
        {"groups",       ctx.auth.groups},
    });
}

}
