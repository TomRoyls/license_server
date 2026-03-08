#include "Router.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace license_server {

namespace {

crow::response serve_static_file(const std::string& static_dir, const std::string& path) {
    auto full = static_dir + "/" + path;
    if (!std::filesystem::exists(full))
        return crow::response(404);
    std::ifstream f(full, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    std::string ext = std::filesystem::path(full).extension().string();
    std::string mime = "application/octet-stream";
    if (ext == ".html") mime = "text/html; charset=utf-8";
    else if (ext == ".js")  mime = "application/javascript";
    else if (ext == ".css") mime = "text/css";
    else if (ext == ".svg") mime = "image/svg+xml";
    else if (ext == ".ico") mime = "image/x-icon";
    crow::response res(200, ss.str());
    res.set_header("Content-Type", mime);
    return res;
}

}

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

    CROW_ROUTE(app, "/<path>")
    ([&](const std::string& path) {
        return serve_static_file(cfg.server.static_dir, path);
    });

    CROW_ROUTE(app, "/")
    ([&]() {
        return serve_static_file(cfg.server.static_dir, "index.html");
    });
}

}
