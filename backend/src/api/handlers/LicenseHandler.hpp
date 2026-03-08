#pragma once

#include <cstdint>

#include <crow.h>
#include <nlohmann/json.hpp>

#include "api/middleware/AuthMiddleware.hpp"
#include "services/LicenseService.hpp"
#include "utils/TimeUtils.hpp"

namespace license_server {

inline nlohmann::json assignment_to_json(const LicenseAssignment& a) {
    return {
        {"id",          a.id},
        {"license_id",  a.license_id},
        {"owner_type",  to_string(a.owner_type)},
        {"owner_id",    a.owner_id},
        {"start_date",  a.start_date  ? nlohmann::json(format_timestamp(*a.start_date))  : nlohmann::json(nullptr)},
        {"end_date",    a.end_date    ? nlohmann::json(format_timestamp(*a.end_date))    : nlohmann::json(nullptr)},
        {"renew_date",  a.renew_date  ? nlohmann::json(format_timestamp(*a.renew_date))  : nlohmann::json(nullptr)},
        {"assigned_at", format_timestamp(a.assigned_at)},
    };
}

inline nlohmann::json license_to_json(const FullLicense& fl) {
    auto& o = fl.object;
    nlohmann::json assignments = nlohmann::json::array();
    for (const auto& a : fl.assignments)
        assignments.push_back(assignment_to_json(a));

    nlohmann::json j = {
        {"id",           o.id},
        {"name",         o.name},
        {"license_type", to_string(o.license_type)},
        {"active",       o.is_active},
        {"created_at",   format_timestamp(o.created_at)},
        {"app_ids",      o.app_ids},
        {"apps",         nlohmann::json::array()},
        {"assignments",  assignments},
    };
    if (fl.subscription) {
        auto& s = *fl.subscription;
        j["subscription"] = {
            {"seats",        s.seats},
            {"is_floating",  s.is_floating},
        };
    }
    if (fl.token_pool) {
        j["token_pool"] = {
            {"initial_balance", fl.token_pool->initial_balance},
            {"current_balance", fl.token_pool->current_balance},
        };
    }
    if (fl.free_quota) {
        j["free_quota"] = {
            {"amount",       fl.free_quota->amount},
            {"reset_period", to_string(fl.free_quota->reset_period)},
        };
    }
    return j;
}

class LicenseHandler {
public:
    explicit LicenseHandler(LicenseService& licenses) : licenses_(licenses) {}

    crow::response list(const crow::request& req, const AuthMiddleware::context& ctx) {
        REQUIRE_AUTH(ctx);
        auto params = crow::query_string(req.url_params);
        nlohmann::json arr = nlohmann::json::array();

        if (params.get("app_id")) {
            auto lics = licenses_.list_for_app(std::stoll(params.get("app_id")));
            for (auto& fl : lics) arr.push_back(license_to_json(fl));
        } else {
            auto lics = licenses_.list_all();
            for (auto& fl : lics) arr.push_back(license_to_json(fl));
        }
        return json_ok(arr);
    }

    crow::response create(const crow::request& req, const AuthMiddleware::context& ctx) {
        REQUIRE_AUTH(ctx);
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");

        std::string name = body.value("name", "");
        auto type        = license_type_from_string(body.value("license_type", "subscription"));
        std::vector<int64_t> app_ids;
        if (body.contains("app_ids"))
            app_ids = body["app_ids"].get<std::vector<int64_t>>();

        auto lic = licenses_.create_license(name, type, app_ids);

        if (type == LicenseType::Subscription || type == LicenseType::Perpetual
                || type == LicenseType::Addon) {
            if (body.contains("subscription")) {
                auto& sd = body["subscription"];
                Subscription sub;
                sub.license_id  = lic.id;
                sub.seats       = sd.value("seats", 1);
                sub.is_floating = sd.value("is_floating", false);
                licenses_.attach_subscription(lic.id, sub);
            }
        } else if (type == LicenseType::Token) {
            int64_t bal = body.value("initial_balance", 0LL);
            licenses_.attach_token_pool(lic.id, bal);
        } else if (type == LicenseType::FreeQuota) {
            int64_t amount = body.value("amount", 0LL);
            auto rp = reset_period_from_string(body.value("reset_period", "never"));
            licenses_.attach_free_quota(lic.id, amount, rp);
        }

        auto full = licenses_.find_full_license(lic.id);
        if (!full) return crow::response(500);
        return json_created(license_to_json(*full));
    }

    crow::response get(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        auto fl = licenses_.find_full_license(id);
        if (!fl) return not_found();
        return json_ok(license_to_json(*fl));
    }

    crow::response deactivate(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        if (!licenses_.deactivate(id)) return not_found();
        return crow::response(204);
    }

    crow::response remove(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        if (!licenses_.remove(id)) return not_found();
        return crow::response(204);
    }

    crow::response list_assignments(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        auto assignments = licenses_.list_assignments(id);
        nlohmann::json arr = nlohmann::json::array();
        for (const auto& a : assignments)
            arr.push_back(assignment_to_json(a));
        return json_ok(arr);
    }

    crow::response create_assignment(const crow::request& req, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");

        auto owner_type = owner_type_from_string(body.value("owner_type", "user"));
        int64_t owner_id = body.value("owner_id", 0LL);
        if (owner_id == 0) return bad_request("owner_id is required");

        std::optional<Timestamp> start_date, end_date, renew_date;
        if (body.contains("start_date") && !body["start_date"].is_null())
            start_date = parse_timestamp(body["start_date"].get<std::string>());
        if (body.contains("end_date") && !body["end_date"].is_null())
            end_date = parse_timestamp(body["end_date"].get<std::string>());
        if (body.contains("renew_date") && !body["renew_date"].is_null())
            renew_date = parse_timestamp(body["renew_date"].get<std::string>());

        try {
            auto a = licenses_.assign(id, owner_type, owner_id, start_date, end_date, renew_date);
            return json_created(assignment_to_json(a));
        } catch (const std::exception& e) {
            return bad_request(std::string("Assignment failed: ") + e.what());
        }
    }

    crow::response delete_assignment(const crow::request&, const AuthMiddleware::context& ctx, int64_t, int64_t aid) {
        REQUIRE_AUTH(ctx);
        if (!licenses_.unassign(aid)) return not_found();
        return crow::response(204);
    }

private:
    LicenseService& licenses_;
};

}
