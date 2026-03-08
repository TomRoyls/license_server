#pragma once

#include <cstdint>
#include <vector>

#include <crow.h>
#include <nlohmann/json.hpp>

#include "api/middleware/AuthMiddleware.hpp"
#include "services/AppService.hpp"
#include "services/GroupService.hpp"
#include "services/LicenseService.hpp"

namespace license_server {

class LicenseCheckHandler {
public:
    LicenseCheckHandler(AppService& apps,
                        GroupService& groups,
                        LicenseService& licenses)
        : apps_(apps), groups_(groups), licenses_(licenses) {}

    crow::response check(const crow::request& req, const AuthMiddleware::context& ctx) {
        if (!ctx.auth.authenticated) return unauthorized();

        auto params = crow::query_string(req.url_params);
        std::string app_slug = params.get("app") ? params.get("app") : "";
        if (app_slug.empty()) return bad_request("Missing 'app' query parameter");

        auto app = apps_.find_by_slug(app_slug);
        if (!app) return not_found("App not found");

        std::vector<int64_t> group_ids;
        for (const auto& g_ext : ctx.auth.groups) {
            auto g = groups_.find_by_external_id(g_ext);
            if (g) group_ids.push_back(g->id);
        }

        auto result = licenses_.check_access(app->id, ctx.auth.user_id, group_ids);
        if (result.granted)
            return json_ok({{"granted", true}, {"license_type", result.license_type}});
        return crow::response(403, nlohmann::json{{"granted", false}, {"reason", result.reason}}.dump());
    }

    crow::response consume_tokens(const crow::request& req, const AuthMiddleware::context& ctx) {
        if (!ctx.auth.authenticated) return unauthorized();
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");

        TokenConsumeRequest tcr{
            .license_id = body.value("license_id", 0LL),
            .user_id    = ctx.auth.user_id,
            .amount     = body.value("amount", 1LL),
            .reason     = body.value("reason", ""),
        };
        if (!licenses_.consume_tokens(tcr))
            return crow::response(402, "{\"error\":\"Insufficient tokens\"}");
        return json_ok({{"consumed", tcr.amount}});
    }

    crow::response floating_checkout(const crow::request& req, const AuthMiddleware::context& ctx) {
        if (!ctx.auth.authenticated) return unauthorized();
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");

        FloatingCheckoutRequest fcr{
            .license_id  = body.value("license_id", 0LL),
            .user_id     = ctx.auth.user_id,
            .ttl_seconds = body.value("ttl_seconds", 3600),
        };
        auto result = licenses_.floating_checkout(fcr);
        if (!result.granted)
            return crow::response(423, nlohmann::json{{"error", result.reason}}.dump());
        return json_ok({{"checked_out", true}, {"license_type", result.license_type}});
    }

    crow::response floating_checkin(const crow::request& req, const AuthMiddleware::context& ctx) {
        if (!ctx.auth.authenticated) return unauthorized();
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");
        int64_t license_id = body.value("license_id", 0LL);
        licenses_.floating_checkin(license_id, ctx.auth.user_id);
        return crow::response(204);
    }

private:
    AppService&     apps_;
    GroupService&   groups_;
    LicenseService& licenses_;
};

}
