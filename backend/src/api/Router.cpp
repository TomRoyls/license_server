#include "Router.hpp"

namespace license_server {

void register_routes(CrowApp& app,
                     OAuthHandler& oauth,
                     AppHandler& app_h,
                     LicenseHandler& license_h,
                     GroupHandler& group_h,
                     LicenseCheckHandler& check_h,
                     const Config& cfg) {

    CROW_ROUTE(app, "/oauth/login")
    ([&](const crow::request& req) {
        return oauth.handle_login(req);
    });

    CROW_ROUTE(app, "/oauth/callback")
    ([&](const crow::request& req) {
        return oauth.handle_callback(req);
    });

    CROW_ROUTE(app, "/api/v1/auth/login").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req) {
        return oauth.handle_login_json(req);
    });

    CROW_ROUTE(app, "/api/v1/auth/logout").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return oauth.handle_logout(req, ctx);
    });

    CROW_ROUTE(app, "/oauth/logout").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return oauth.handle_logout(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/me")
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return oauth.handle_me(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/auth/me").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return oauth.handle_me(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/apps").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return app_h.list(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/apps").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return app_h.create(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/apps/<int>").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return app_h.get(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/apps/<int>").methods(crow::HTTPMethod::PUT)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return app_h.update(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/apps/<int>").methods(crow::HTTPMethod::DELETE)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return app_h.remove(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/licenses").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return license_h.list(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/licenses").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return license_h.create(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/licenses/<int>").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return license_h.get(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/licenses/<int>/deactivate").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return license_h.deactivate(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/licenses/<int>").methods(crow::HTTPMethod::DELETE)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return license_h.remove(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/licenses/<int>/assignments").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return license_h.list_assignments(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/licenses/<int>/assignments").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return license_h.create_assignment(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/licenses/<int>/assignments/<int>").methods(crow::HTTPMethod::DELETE)
    ([&](const crow::request& req, int64_t id, int64_t aid) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return license_h.delete_assignment(req, ctx, id, aid);
    });

    CROW_ROUTE(app, "/api/v1/groups").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return group_h.list(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/groups").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return group_h.create(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/groups/<int>").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return group_h.get(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/groups/<int>/members").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return group_h.members(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/groups/<int>/licenses").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return group_h.assign_license(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/groups/<int>").methods(crow::HTTPMethod::DELETE)
    ([&](const crow::request& req, int64_t id) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return group_h.remove(req, ctx, id);
    });

    CROW_ROUTE(app, "/api/v1/check").methods(crow::HTTPMethod::GET)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return check_h.check(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/tokens/consume").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return check_h.consume_tokens(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/floating/checkout").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return check_h.floating_checkout(req, ctx);
    });

    CROW_ROUTE(app, "/api/v1/floating/checkin").methods(crow::HTTPMethod::POST)
    ([&](const crow::request& req) {
        auto& ctx = app.get_context<AuthMiddleware>(req);
        return check_h.floating_checkin(req, ctx);
    });

}

}
