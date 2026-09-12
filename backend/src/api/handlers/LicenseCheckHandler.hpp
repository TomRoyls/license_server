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

        int64_t amount = 1;
        if (body.contains("amount")) {
            if (!body["amount"].is_number_integer() || body["amount"].get<int64_t>() <= 0)
                return bad_request("amount must be a positive integer");
            amount = body["amount"].get<int64_t>();
        }
        if (!body.contains("license_id") || !body["license_id"].is_number_integer()
                || body["license_id"].get<int64_t>() <= 0)
            return bad_request("license_id must be a positive integer");

        TokenConsumeRequest tcr{
            .license_id = body["license_id"].get<int64_t>(),
            .user_id    = ctx.auth.user_id,
            .amount     = amount,
            .reason     = body.contains("reason") && body["reason"].is_string()
                          ? body["reason"].get<std::string>() : "",
        };

        std::vector<int64_t> group_ids;
        for (const auto& g_ext : ctx.auth.groups) {
            auto g = groups_.find_by_external_id(g_ext);
            if (g) group_ids.push_back(g->id);
        }
        if (!licenses_.has_active_assignment(tcr.license_id, ctx.auth.user_id, group_ids))
            return forbidden("No active assignment for this license");

        if (!licenses_.consume_tokens(tcr))
            return crow::response(409, nlohmann::json{{"error", "Insufficient tokens"}}.dump());
        return json_ok({{"consumed", tcr.amount}});
    }

    crow::response floating_checkout(const crow::request& req, const AuthMiddleware::context& ctx) {
        if (!ctx.auth.authenticated) return unauthorized();
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");

        int32_t ttl_seconds = 3600;
        if (body.contains("ttl_seconds")) {
            if (!body["ttl_seconds"].is_number_integer())
                return bad_request("ttl_seconds must be an integer between 1 and 604800");
            int64_t ttl = body["ttl_seconds"].get<int64_t>();
            if (ttl < 1 || ttl > 604800)
                return bad_request("ttl_seconds must be an integer between 1 and 604800");
            ttl_seconds = static_cast<int32_t>(ttl);
        }

        if (!body.contains("license_id") || !body["license_id"].is_number_integer()
                || body["license_id"].get<int64_t>() <= 0)
            return bad_request("license_id must be a positive integer");

        FloatingCheckoutRequest fcr{
            .license_id  = body["license_id"].get<int64_t>(),
            .user_id     = ctx.auth.user_id,
            .ttl_seconds = ttl_seconds,
        };

        std::vector<int64_t> group_ids;
        for (const auto& g_ext : ctx.auth.groups) {
            auto g = groups_.find_by_external_id(g_ext);
            if (g) group_ids.push_back(g->id);
        }
        if (!licenses_.has_active_assignment(fcr.license_id, ctx.auth.user_id, group_ids))
            return forbidden("No active assignment for this license");

        auto result = licenses_.floating_checkout(fcr);
        if (!result.granted)
            return crow::response(409, nlohmann::json{{"error", result.reason}}.dump());
        return json_ok({{"checked_out", true}, {"license_type", result.license_type}});
    }

    crow::response floating_checkin(const crow::request& req, const AuthMiddleware::context& ctx) {
        if (!ctx.auth.authenticated) return unauthorized();
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");
        if (!body.contains("license_id") || !body["license_id"].is_number_integer()
                || body["license_id"].get<int64_t>() <= 0)
            return bad_request("license_id must be a positive integer");
        int64_t license_id = body["license_id"].get<int64_t>();
        licenses_.floating_checkin(license_id, ctx.auth.user_id);
        return crow::response(204);
    }

private:
    AppService&     apps_;
    GroupService&   groups_;
    LicenseService& licenses_;
};

}
