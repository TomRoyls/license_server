#pragma once

#include <cstdint>

#include <crow.h>
#include <nlohmann/json.hpp>

#include "api/middleware/AuthMiddleware.hpp"
#include "services/AppService.hpp"
#include "utils/TimeUtils.hpp"

namespace license_server {

inline nlohmann::json app_to_json(const App& a) {
    return {
        {"id",          a.id},
        {"slug",        a.slug},
        {"name",        a.name},
        {"description", a.description.value_or("")},
        {"created_at",  format_timestamp(a.created_at)},
    };
}

class AppHandler {
public:
    explicit AppHandler(AppService& apps) : apps_(apps) {}

    crow::response list(const crow::request&, const AuthMiddleware::context& ctx) {
        if (!ctx.auth.is_admin) return forbidden();
        auto all = apps_.list_all();
        nlohmann::json arr = nlohmann::json::array();
        for (auto& a : all) arr.push_back(app_to_json(a));
        return json_ok(arr);
    }

    crow::response create(const crow::request& req, const AuthMiddleware::context& ctx) {
        if (!ctx.auth.is_admin) return forbidden();
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded() || !body.contains("slug") || !body.contains("name"))
            return bad_request("Missing slug or name");
        std::optional<std::string> desc;
        if (body.contains("description")) desc = body["description"].get<std::string>();
        auto app = apps_.create(body["slug"], body["name"], desc);
        return json_created(app_to_json(app));
    }

    crow::response get(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        if (!ctx.auth.is_admin) return forbidden();
        auto app = apps_.find_by_id(id);
        if (!app) return not_found();
        return json_ok(app_to_json(*app));
    }

    crow::response update(const crow::request& req, const AuthMiddleware::context& ctx, int64_t id) {
        if (!ctx.auth.is_admin) return forbidden();
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded() || !body.contains("name"))
            return bad_request("Missing name");
        std::optional<std::string> desc;
        if (body.contains("description")) desc = body["description"].get<std::string>();
        if (!apps_.update(id, body["name"], desc)) return not_found();
        auto app = apps_.find_by_id(id);
        return json_ok(app_to_json(*app));
    }

    crow::response remove(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        if (!ctx.auth.is_admin) return forbidden();
        if (!apps_.remove(id)) return not_found();
        return crow::response(204);
    }

private:
    AppService& apps_;
};

}
